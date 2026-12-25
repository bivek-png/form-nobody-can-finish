$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot 'FormNobodyCanFinish.uproject'
$ArtifactRoot = Join-Path $ProjectRoot 'TestArtifacts'
New-Item -ItemType Directory -Force $ArtifactRoot | Out-Null
if (!$env:UBA_ROOT) { $env:UBA_ROOT = Join-Path $ProjectRoot 'Saved/UBA' }

function Resolve-Engine([string]$Root) {
    if (!$Root) {
        $manifest = Join-Path $env:ProgramData 'Epic/UnrealEngineLauncher/LauncherInstalled.dat'
        $association = (Get-Content $ProjectFile -Raw | ConvertFrom-Json).EngineAssociation
        if (Test-Path $manifest) {
            $installation = (Get-Content $manifest -Raw | ConvertFrom-Json).InstallationList |
                Where-Object AppName -eq "UE_$association" | Select-Object -First 1
            if ($installation) { $Root = $installation.InstallLocation }
        }
    }
    if (!$Root -or !(Test-Path (Join-Path $Root 'Engine/Build/Build.version'))) {
        throw 'Unreal Engine was not found. Pass -EngineRoot with the installed Unreal folder.'
    }
    (Resolve-Path -LiteralPath $Root).Path
}

function Invoke-Logged([string]$Program, [string[]]$Options, [string]$Log) {
    Write-Host "$Program $($Options -join ' ')"
    & $Program @Options *> $Log
    $code = $LASTEXITCODE
    Get-Content $Log -Tail 32
    if ($code -ne 0) { throw "Exit $code from $Program. See $Log." }
}
