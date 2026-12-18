# Build the standalone Arc probe using the repository's MSVC build script.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

cmd /d /c "`"$root\build.cmd`""
if ($LASTEXITCODE -ne 0) { throw "build failed" }

Write-Host "Built build\ArcPreservationProbe.exe" -ForegroundColor Green
