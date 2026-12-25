param([string]$EngineRoot, [ValidateSet('Development','Shipping')][string]$Configuration='Development', [switch]$Game)
. "$PSScriptRoot/common.ps1"
$engine = Resolve-Engine $EngineRoot
$target = if ($Game) { 'FormNobodyCanFinish' } else { 'FormNobodyCanFinishEditor' }
Invoke-Logged (Join-Path $engine 'Engine/Build/BatchFiles/Build.bat') @(
    $target, 'Win64', $Configuration, "-Project=$ProjectFile", '-NoHotReload', '-NoUBA', '-UBADisableRemote',
    "-Log=$ArtifactRoot/UBT_$target.log"
) (Join-Path $ArtifactRoot "Build_$target.log")
