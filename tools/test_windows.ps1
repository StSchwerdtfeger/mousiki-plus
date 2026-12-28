# Builds Mousiki with its tests and runs them on this computer; everything that is printed also goes into test-windows.log.
#
#   .\tools\test_windows.ps1                  everything: unit tests, script tests, screen tests (about an hour)
#   .\tools\test_windows.ps1 -NoScreens       without the screen tests (a few minutes)
#   .\tools\test_windows.ps1 -Only mode_keys,bottom_row      these screen tests only
#
# Needs what setup.ps1 installs (CMake, the MSVC build tools) and Python 3; the screen tests install `pyte` with pip.
# A second build folder (build-tests) is used, so that the one of setup.ps1 is left alone. While it runs, a quiet tone is
# played for a few seconds (the test of what LISTEN records).
param(
    [switch]$NoScreens,
    [string[]]$Only
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build-tests'
$log = Join-Path $root 'test-windows.log'
Set-Content -Path $log -Value "Mousiki tests, $(Get-Date -Format s)" -Encoding utf8

# (the tests print titles in other scripts: UTF-8 both ways, and one encoding for the whole log)
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

function Write-Log([string]$line, [string]$colour) {
    Add-Content -Path $log -Value $line -Encoding utf8
    if ($colour) { Write-Host $line -ForegroundColor $colour } else { Write-Host $line }
}

function Invoke-Logged([string]$what, [scriptblock]$command) {
    Write-Log "`n==> $what" 'Cyan'
    # (a program's messages on stderr are not errors of this script: only its exit code counts)
    $old = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    & $command 2>&1 | ForEach-Object { Write-Log "$_" }
    $code = $LASTEXITCODE
    $ErrorActionPreference = $old
    return $code
}

$python = (Get-Command python -ErrorAction SilentlyContinue)
if (-not $python) { throw 'Python 3 was not found (winget install Python.Python.3.12)' }

if ((Invoke-Logged 'Configuring' { cmake -S $root -B $build -DCMAKE_BUILD_TYPE=Release -DMOUSIKI_BUILD_TESTS=ON }) -ne 0) { throw 'cmake failed' }
if ((Invoke-Logged 'Building' { cmake --build $build --config Release --target mousiki mousiki_tests --parallel }) -ne 0) {
    throw "the build failed: send $log"
}

$failed = @()
$env:MOUSIKI_AUDIO_TEST = '1'
if ((Invoke-Logged 'Unit and script tests' { ctest --test-dir $build -C Release --output-on-failure -E ui_smoke }) -ne 0) {
    $failed += 'unit / script tests'
}
Remove-Item Env:\MOUSIKI_AUDIO_TEST

if (-not $NoScreens) {
    if ((Invoke-Logged 'Installing pyte (the terminal model of the screen tests)' { python -m pip install --quiet pyte }) -ne 0) {
        throw 'pip could not install pyte'
    }
    $player = Join-Path $build 'Release\mousiki.exe'
    if (-not (Test-Path $player)) { $player = Join-Path $build 'mousiki.exe' }
    $arguments = @((Join-Path $root 'tests\ui_smoke.py'), $player, '--scripts', (Join-Path $root 'scripts'))
    if ($Only) { $arguments += @('--only', ($Only -join ',')) }
    if ((Invoke-Logged 'Screen tests' { python @arguments }) -ne 0) { $failed += 'screen tests' }
}

if ($failed) {
    Write-Log "`nFAILED: $($failed -join ', ') -- send $log" 'Red'
    exit 1
}
Write-Log "`nAll tests passed." 'Green'
