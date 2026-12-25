param([ValidateSet(720,1080)][int]$Height=720,[switch]$CaptureStartup)
. "$PSScriptRoot/common.ps1"
$release = Join-Path $ProjectRoot 'Builds/Windows/Windows'
$exe = Join-Path $release 'FormNobodyCanFinish.exe'
if (!(Test-Path $exe)) { throw 'Build and package the game first.' }
$width = [int]($Height * 16 / 9)
$log = Join-Path $ArtifactRoot "Packaged_$Height.log"
$params = @('-windowed', "-ResX=$width", "-ResY=$Height", '-log', ('-abslog="{0}"' -f $log))
if ($CaptureStartup) {
    $shot = Join-Path $ArtifactRoot "Title_$Height.png"
    $params += ('-ExecCmds="HighResShot filename={0}"' -f $shot)
}
$process = Start-Process -FilePath $exe -WorkingDirectory $release -ArgumentList $params -PassThru
Write-Output "Started packaged launcher PID $($process.Id) at ${width}x${Height}. Check $log for rendered startup and errors."
if ($CaptureStartup) { Write-Output "Requested $shot. Verify image contents after it is written." }
Write-Output 'For an uninterrupted human recording, use Windows Game Bar (Win+Alt+R) or OBS while playing manually.'
