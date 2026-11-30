# Prints the version from CMakeLists.txt: project(DevilDJ VERSION x.y.z) plus DEVILDJ_PRERELEASE ("1.0.0-rc.1", or
# "1.0.0" when the label is empty). Used by build_installer.ps1 and make_release.ps1 (docs/RELEASE.md).
$cmake = Get-Content -Raw (Join-Path (Split-Path -Parent $PSScriptRoot) 'CMakeLists.txt')
$number = [regex]::Match($cmake, 'project\(DevilDJ VERSION ([0-9]+\.[0-9]+\.[0-9]+)').Groups[1].Value
if (-not $number) { throw 'No project(DevilDJ VERSION x.y.z) in CMakeLists.txt' }
$label = [regex]::Match($cmake, 'set\(DEVILDJ_PRERELEASE "([0-9A-Za-z.-]*)"\)').Groups[1].Value
if ($label) { "$number-$label" } else { $number }
