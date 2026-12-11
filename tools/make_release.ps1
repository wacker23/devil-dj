# Makes a release (P8-11, docs/RELEASE.md): checks the tree is clean, builds Release, runs the tests, builds the
# installer and gathers what the GitHub release needs into build\release\<version>\:
#   Devil-DJ-<version>-setup.exe    the installer (attach to the release)
#   Devil-DJ-<version>-symbols.zip  the exe and its PDB, to read crash files from this build (keep, don't attach)
#   SHA256SUMS.txt                  checksums of both
#   release-notes.md                a draft from the commits since the last tag
# Usage: tools\make_release.ps1 [-SkipTests] [-AllowDirty]
param([switch]$SkipTests, [switch]$AllowDirty)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build\windows-x64'
Push-Location $root
try {
    $version = & (Join-Path $PSScriptRoot 'version.ps1')
    Write-Host "Devil-DJ $version"

    if (-not $AllowDirty -and (git status --porcelain)) { throw 'The working tree has changes: commit them first (or -AllowDirty for a trial run)' }
    # Only the build's own exe is replaced; an installed Devil-DJ (AppData\Local\Programs) can keep playing.
    $built = Join-Path $build 'src\app\DevilDJ_artefacts\Release\Devil-DJ.exe'
    if (Get-Process Devil-DJ -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $built }) { throw "Close the Devil-DJ started from the build ($built) first: the build replaces its exe" }

    cmake --preset windows-x64 | Out-Null
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
    cmake --build --preset windows-x64-release
    if ($LASTEXITCODE -ne 0) { throw 'The Release build failed' }
    if (-not $SkipTests) {
        # ctest prints "Errors while running CTest" on stderr when a test fails; under 'Stop' Windows PowerShell 5.1
        # turns that into a terminating error before the rerun, so the exit code is checked by hand here.
        $ErrorActionPreference = 'Continue'
        ctest --preset windows-x64-release --timeout 1500 -j4 --output-on-failure 2>&1 | Out-Host
        if ($LASTEXITCODE -ne 0) {
            Write-Host 'Some tests failed; running the failed ones again alone (timing tests fail under load)...'
            ctest --preset windows-x64-release --timeout 1500 --rerun-failed --output-on-failure 2>&1 | Out-Host
            if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
        }
        $ErrorActionPreference = 'Stop'
    }
    & (Join-Path $PSScriptRoot 'build_installer.ps1') -SkipBuild | Out-Null

    $out = Join-Path $root "build\release\$version"
    New-Item -ItemType Directory -Force $out | Out-Null
    $setup = Join-Path $build "installer\Devil-DJ-$version-setup.exe"
    Copy-Item $setup $out -Force
    $bin = Join-Path $build 'src\app\DevilDJ_artefacts\Release'
    $pdb = Join-Path $bin 'Devil-DJ.pdb'
    if (-not (Test-Path $pdb)) { throw "No PDB at $pdb (Release builds must write one: DEVILDJ release flags /Zi /DEBUG)" }
    $symbols = Join-Path $out "Devil-DJ-$version-symbols.zip"
    Compress-Archive -Force -Path (Join-Path $bin 'Devil-DJ.exe'), $pdb -DestinationPath $symbols

    $sums = Get-ChildItem $out -File | Where-Object { $_.Extension -in '.exe', '.zip' } | ForEach-Object {
        "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $_.Name
    }
    $sums | Set-Content -Encoding ascii (Join-Path $out 'SHA256SUMS.txt')

    $last = git tag --list 'v*' --merged HEAD --sort=-creatordate | Select-Object -First 1 # none before the first release
    $range = if ($last) { "$last..HEAD" } else { 'HEAD' }
    $log = git log $range --pretty=format:'- %s' --no-merges | Select-Object -First 200
    $notes = @("# Devil-DJ $version", '', 'Install: run the setup. Windows may say "Windows protected your PC" (the installer is not signed yet): More info > Run anyway. Your library and settings stay when you update.', '', '## Changes', '') + $log
    $notes | Set-Content -Encoding utf8 (Join-Path $out 'release-notes.md')

    Write-Host ''
    Write-Host "Done: $out"
    Get-ChildItem $out | Format-Table Name, Length -AutoSize | Out-String | Write-Host
    Write-Host "Next (docs/RELEASE.md): git tag v$version; git push origin <branch> v$version; then publish the release on GitHub with the setup attached."
}
finally { Pop-Location }
