$ErrorActionPreference = 'Stop'

function Ensure-Command([string]$Name, [string]$WingetId) {
    if (Get-Command $Name -ErrorAction SilentlyContinue) { return }
    winget install --id $WingetId --accept-package-agreements --accept-source-agreements
}

Ensure-Command 'cmake' 'Kitware.CMake'
Ensure-Command 'dotnet' 'Microsoft.DotNet.SDK.10'
Ensure-Command 'git' 'Git.Git'

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    winget install --id Microsoft.VisualStudio.2022.Community --accept-package-agreements --accept-source-agreements
}

if (Test-Path $vswhere) {
    $vsWithCpp = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vsWithCpp) {
        $vsPath = & $vswhere -latest -products * -property installationPath
        $installer = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vs_installer.exe"
        if ($vsPath -and (Test-Path $installer)) {
            & $installer modify --installPath $vsPath --add Microsoft.VisualStudio.Workload.NativeDesktop --includeRecommended --passive --force
        }
    }
}
