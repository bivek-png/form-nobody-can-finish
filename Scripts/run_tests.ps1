param([string]$EngineRoot, [string]$CacheDirectory)
. "$PSScriptRoot/common.ps1"
$engine = Resolve-Engine $EngineRoot
if (!$CacheDirectory) { $CacheDirectory = Join-Path ([IO.Path]::GetTempPath()) 'FormOfficeDDC' }
$cache = (New-Item -ItemType Directory -Force $CacheDirectory).FullName
$log = Join-Path $ArtifactRoot 'Automation.log'
Invoke-Logged (Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') @(
    $ProjectFile, '/Game/Maps/L_MainOffice', '-Unattended', '-NullRHI', '-NoSound', '-NoSplash', '-NoZenAutoLaunch',
    '-DDC=InstalledNoZenLocalFallback', "-LocalDataCachePath=$cache", '-ExecCmds=Automation RunTests ^Form.',
    '-TestExit=Automation Test Queue Empty', "-ReportExportPath=$ArtifactRoot/Automation", "-abslog=$log", '-stdout'
) (Join-Path $ArtifactRoot 'Automation_Console.log')
$report = Get-Content (Join-Path $ArtifactRoot 'Automation/index.json') -Raw | ConvertFrom-Json
$report | Select-Object succeeded,succeededWithWarnings,failed,notRun
if (($report.succeeded + $report.succeededWithWarnings) -lt 3 -or $report.failed -gt 0 -or $report.notRun -gt 0) { throw 'Expected three passing Form automation tests.' }
