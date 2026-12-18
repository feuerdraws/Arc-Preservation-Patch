$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $repoRoot

$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    $vswhere = Join-Path $env:ProgramFiles "Microsoft Visual Studio\Installer\vswhere.exe"
}

$vsDevCmd = $null
if (Test-Path $vswhere) {
    $installPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($installPath) {
        $candidate = Join-Path $installPath "Common7\Tools\VsDevCmd.bat"
        if (Test-Path $candidate) { $vsDevCmd = $candidate }
    }
}

if (-not $vsDevCmd) {
    throw "Visual Studio C++ Build Tools were not found. Install the Desktop development with C++ workload, then retry."
}

$command = 'call "' + $vsDevCmd + '" -arch=x64 >nul && call build.cmd'
& $env:ComSpec /d /s /c "`"$command`""
if ($LASTEXITCODE -ne 0) { throw "Build failed with exit code $LASTEXITCODE." }

Write-Host "Arc Preservation Probe built successfully." -ForegroundColor Green
