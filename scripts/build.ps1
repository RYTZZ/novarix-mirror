$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')

if (-not (Get-Command cl -ErrorAction SilentlyContinue)) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($vsPath) {
            $devShell = Join-Path $vsPath 'Common7\Tools\Launch-VsDevShell.ps1'
            if (Test-Path $devShell) {
                & $devShell -Arch amd64 -SkipAutomaticLocation | Out-Null
            }
        }
    }
}

function Invoke-Step([scriptblock]$Step) {
    & $Step
    if ($LASTEXITCODE -ne 0) { throw "Step failed with exit code $LASTEXITCODE" }
}

Invoke-Step { cmake --preset x64 }
Invoke-Step { cmake --build --preset release }
Invoke-Step { ctest --preset release }
Invoke-Step { dotnet publish apps/desktop/NOVARIX.Mirror/NOVARIX.Mirror.csproj -c Release -p:Platform=x64 -o artifacts/app }
