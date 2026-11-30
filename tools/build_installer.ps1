# Builds the Devil-DJ installer (P8-06): the Release build, THIRD_PARTY_NOTICES.txt, then Inno Setup's compiler.
# Output: build\windows-x64\installer\Devil-DJ-<version>-setup.exe
# Usage: tools\build_installer.ps1 [-SkipBuild]
param([switch]$SkipBuild)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build\windows-x64'

# The version: project(DevilDJ VERSION x.y.z) plus DEVILDJ_PRERELEASE in CMakeLists.txt ("1.0.0-rc.1").
$version = & (Join-Path $PSScriptRoot 'version.ps1')
$numeric = ($version -split '-')[0]

if (-not $SkipBuild) {
    cmake --build --preset windows-x64-release
    if ($LASTEXITCODE -ne 0) { throw 'The Release build failed' }
}
python (Join-Path $root 'tools\make_notices.py') --build $build --out (Join-Path $build 'installer\THIRD_PARTY_NOTICES.txt')
if ($LASTEXITCODE -ne 0) { throw 'make_notices failed (a shipped package without its licence text)' }
python (Join-Path $root 'tools\make_user_guide.py') --out (Join-Path $build 'installer\user-guide')
if ($LASTEXITCODE -ne 0) { throw 'make_user_guide failed' }

$iscc = @(
    (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
    (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 is not installed (winget install JRSoftware.InnoSetup)' }

& $iscc "/DAppVersion=$version" "/DNumericVersion=$numeric" "/DBuildDir=$build" (Join-Path $root 'installer\DevilDJ.iss')
if ($LASTEXITCODE -ne 0) { throw 'ISCC failed' }
Get-Item (Join-Path $build "installer\Devil-DJ-$version-setup.exe")
