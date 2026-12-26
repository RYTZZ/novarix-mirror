$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')

ctest --preset release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Tests failed with exit code $LASTEXITCODE" }
