# Installs what the Windows build needs: Git, MSYS2 and in it the MinGW-w64 (UCRT64) g++,
# CMake and Ninja. Uses winget (built into Windows 11). Run via install-deps.cmd.
param(
    [string]$Msys2 = 'C:\msys64'
)
$ErrorActionPreference = 'Stop'

function Step($text)
{
    Write-Host "== $text" -ForegroundColor Cyan
}

function Winget-Install($id)
{
    winget install --id $id --exact --source winget --accept-package-agreements --accept-source-agreements
    if ($LASTEXITCODE -ne 0 -and $LASTEXITCODE -ne -1978335189)
    {
        throw "winget could not install $id (code $LASTEXITCODE)"
    }
}

if (-not (Get-Command winget -ErrorAction SilentlyContinue))
{
    throw 'winget is missing: install "App Installer" from Microsoft Store and run this again'
}

if (Get-Command git -ErrorAction SilentlyContinue)
{
    Step "Git is there: $(git --version)"
}
else
{
    Step 'Installing Git'
    Winget-Install 'Git.Git'
}

$bash = Join-Path $Msys2 'usr\bin\bash.exe'
if (Test-Path $bash)
{
    Step "MSYS2 is there: $Msys2"
}
else
{
    Step 'Installing MSYS2'
    Winget-Install 'MSYS2.MSYS2'
    if (-not (Test-Path $bash))
    {
        throw "MSYS2 is not in $Msys2; run again with -Msys2 <folder where it is>"
    }
}

function Pacman($arguments)
{
    & $bash -lc "pacman $arguments"
    if ($LASTEXITCODE -ne 0)
    {
        throw "pacman $arguments failed (code $LASTEXITCODE)"
    }
}

Step 'Updating MSYS2 (twice: the first pass may update pacman itself)'
Pacman '-Syu --noconfirm'
Pacman '-Syu --noconfirm'

Step 'Installing g++, CMake, Ninja (UCRT64)'
Pacman '-S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja'

$bin = Join-Path $Msys2 'ucrt64\bin'
Step 'Ready'
& (Join-Path $bin 'g++.exe') --version | Select-Object -First 1
& (Join-Path $bin 'cmake.exe') --version | Select-Object -First 1
Write-Host 'Now build and play: scripts\windows\build.cmd -Run'
