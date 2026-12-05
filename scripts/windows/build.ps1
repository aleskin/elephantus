# Builds the game on Windows with the MinGW-w64 g++ from MSYS2 (install-deps.ps1 puts it there).
# Run via build.cmd:
#   build.cmd               build into build\
#   build.cmd -Run          build and play (-Level 3 starts the elephant at level 3)
#   build.cmd -Dev          build and play the dev build (keys 1..9 - level, R - again)
#   build.cmd -Test         build and run the core tests
#   build.cmd -Clean        delete build\ first
param(
    [switch]$Run,
    [switch]$Dev,
    [switch]$Test,
    [switch]$Clean,
    [int]$Level = 0,
    [string]$Msys2 = 'C:\msys64'
)
$ErrorActionPreference = 'Stop'

function Check($what)
{
    if ($LASTEXITCODE -ne 0)
    {
        throw "$what failed (code $LASTEXITCODE)"
    }
}

$bin = Join-Path $Msys2 'ucrt64\bin'
if (-not (Test-Path (Join-Path $bin 'g++.exe')))
{
    throw "no g++ in $bin; run scripts\windows\install-deps.cmd first"
}
$env:PATH = "$bin;$env:PATH"

$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Push-Location $root
try
{
    if ($Clean -and (Test-Path build))
    {
        Remove-Item -Recurse -Force build
    }
    if (-not (Test-Path build\build.ninja))
    {
        cmake -S . -B build -G Ninja -DCE_WERROR=OFF
        Check 'cmake configure'
    }
    cmake --build build
    Check 'build'

    if ($Test)
    {
        ctest --test-dir build --output-on-failure
        Check 'tests'
    }
    if ($Run -or $Dev)
    {
        $exe = if ($Dev) { 'build\circus_elephant_dev.exe' } else { 'build\circus_elephant.exe' }
        $gameArgs = @()
        if ($Level -gt 0)
        {
            $gameArgs += @('--level', "$Level")
        }
        & $exe @gameArgs
    }
}
finally
{
    Pop-Location
}
