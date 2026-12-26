$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')

if (-not (Test-Path 'artifacts\app\NOVARIX.Mirror.exe')) {
    throw 'artifacts\app\NOVARIX.Mirror.exe not found. Run scripts\build.ps1 first.'
}

$releaseDir = 'artifacts\release'
New-Item -ItemType Directory -Force -Path $releaseDir | Out-Null

$portableZip = Join-Path $releaseDir 'NOVARIX.Mirror.Portable.zip'
if (Test-Path $portableZip) { Remove-Item -Force $portableZip }
Compress-Archive -Path 'artifacts\app\*' -DestinationPath $portableZip

Copy-Item 'LICENSE' (Join-Path $releaseDir 'LICENSE') -Force
Copy-Item 'THIRD_PARTY_NOTICES.md' (Join-Path $releaseDir 'THIRD_PARTY_NOTICES.md') -Force
Copy-Item 'README.md' (Join-Path $releaseDir 'README.md') -Force

$iscc = Get-Command iscc -ErrorAction SilentlyContinue
if (-not $iscc) {
    $defaultIscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
    if (Test-Path $defaultIscc) { $iscc = Get-Command $defaultIscc }
}
if ($iscc) {
    & $iscc.Source 'installer\inno-setup\novarix-mirror.iss'
    if ($LASTEXITCODE -ne 0) { throw "ISCC failed with exit code $LASTEXITCODE" }
}

$checksumFile = Join-Path $releaseDir 'SHA256SUMS.txt'
Get-ChildItem -Path $releaseDir -File | Where-Object { $_.Name -ne 'SHA256SUMS.txt' } | ForEach-Object {
    $hash = (Get-FileHash -Path $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $($_.Name)"
} | Set-Content -Path $checksumFile -Encoding UTF8
