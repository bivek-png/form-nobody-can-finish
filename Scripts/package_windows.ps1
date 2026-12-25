param([string]$EngineRoot, [ValidateSet('Development','Shipping')][string]$Configuration='Development', [string]$CacheDirectory)
. "$PSScriptRoot/common.ps1"
$engine = Resolve-Engine $EngineRoot
if (!$CacheDirectory) { $CacheDirectory = Join-Path ([IO.Path]::GetTempPath()) 'FormOfficeDDC' }
$cache = (New-Item -ItemType Directory -Force $CacheDirectory).FullName
$archive = Join-Path $ProjectRoot 'Builds/Windows'
Invoke-Logged (Join-Path $engine 'Engine/Build/BatchFiles/RunUAT.bat') @(
    'BuildCookRun', "-project=$ProjectFile", '-noP4', '-platform=Win64', "-clientconfig=$Configuration", '-build',
    '-cook', '-stage', '-pak', '-archive', "-archivedirectory=$archive", '-unattended', '-utf8output', '-UbtArgs=-NoUBA -UBADisableRemote',
    "-AdditionalCookerOptions=-NoZenAutoLaunch -DDC=InstalledNoZenLocalFallback -LocalDataCachePath=`"$cache`""
) (Join-Path $ArtifactRoot 'Package_Win64.log')
$release = Join-Path $archive 'Windows'
$exe = Get-Item (Join-Path $release 'FormNobodyCanFinish.exe')
$pak = Get-ChildItem $release -Recurse -File -Filter '*.pak'
if (!$exe.Length -or !$pak) { throw 'Packaged executable or content archive is missing.' }
$pakTool = Join-Path $engine 'Engine/Binaries/Win64/UnrealPak.exe'
$listing = Join-Path $ArtifactRoot 'Pak_Contents.log'
foreach ($item in $pak) { & $pakTool $item.FullName -List *> $listing; if (Select-String -LiteralPath $listing -SimpleMatch 'Data/cases.json' -Quiet) { break } }
if (!(Select-String -LiteralPath $listing -SimpleMatch 'Data/cases.json' -Quiet)) { throw 'The package is missing staged case JSON.' }
$exe.FullName
