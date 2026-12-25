param([string]$EngineRoot)
. "$PSScriptRoot/common.ps1"
$engine = Resolve-Engine $EngineRoot
$report = & {
    Get-Date -Format o
    whoami
    (Get-Culture).Name
    Get-Content (Join-Path $engine 'Engine/Build/Build.version')
    Get-ItemProperty 'HKLM:/SOFTWARE/Microsoft/Windows NT/CurrentVersion' | Select-Object CurrentBuild,DisplayVersion | Format-List
    Get-ItemProperty 'HKLM:/HARDWARE/DESCRIPTION/System/CentralProcessor/0' | Select-Object ProcessorNameString | Format-List
    try { Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory | Format-List } catch { $_.Exception.Message }
    try { Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion | Format-List } catch { $_.Exception.Message }
    Get-PSDrive -PSProvider FileSystem | Format-Table Name,Free,Used
    Get-Command codex,git,node,python,dotnet -ErrorAction SilentlyContinue | Format-Table Name,Source
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (Test-Path $vswhere) { & $vswhere -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json }
    else { Write-Output 'Visual Studio Installer vswhere not found.' }
    $sdk = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10/Include'
    if (Test-Path $sdk) { Get-ChildItem $sdk -Name }
    else { Write-Output 'Windows SDK include folder not found.' }
}
$formatted = $report | Out-String -Width 240
Set-Content (Join-Path $ArtifactRoot 'Environment.txt') -Value $formatted
$formatted
