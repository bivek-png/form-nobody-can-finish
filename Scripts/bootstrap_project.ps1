param([string]$EngineRoot, [string]$CacheDirectory)
. "$PSScriptRoot/common.ps1"
$engine = Resolve-Engine $EngineRoot
if (!(Test-Path $ProjectFile)) { throw 'Project descriptor is missing. Restore the source distribution.' }
if ((Test-Path (Join-Path $ProjectRoot 'Content/Maps/L_MainOffice.umap')) -and (Test-Path (Join-Path $ProjectRoot 'Content/Materials/M_OfficePaint.uasset'))) {
    Write-Host 'The Unreal office map and paint material already exist.'
    return
}
if (!$CacheDirectory) { $CacheDirectory = Join-Path ([IO.Path]::GetTempPath()) 'FormOfficeDDC' }
$cache = (New-Item -ItemType Directory -Force $CacheDirectory).FullName
Invoke-Logged (Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') @(
    $ProjectFile, '-run=pythonscript', "-script=$PSScriptRoot/generate_assets.py", '-NullRHI', '-Unattended',
    '-NoZenAutoLaunch', '-DDC=InstalledNoZenLocalFallback', "-LocalDataCachePath=$cache", '-stdout',
    "-abslog=$ArtifactRoot/Generate_Map.log"
) (Join-Path $ArtifactRoot 'Generate_Map_Console.log')
if (!(Test-Path (Join-Path $ProjectRoot 'Content/Maps/L_MainOffice.umap'))) { throw 'Editor did not save the office map.' }
