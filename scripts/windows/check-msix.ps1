# Registers the folder made by package-msix.ps1 on a real Windows the way the Store would install it, and
# removes it again. Turns the developer mode on: without it Windows takes only signed packages.
#   check-msix.ps1 -Layout elephantus.msix.files
param(
    [Parameter(Mandatory)][string]$Layout
)
$ErrorActionPreference = 'Stop'

$unlock = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\AppModelUnlock'
if (-not (Test-Path $unlock))
{
    New-Item $unlock -Force | Out-Null
}
Set-ItemProperty $unlock AllowDevelopmentWithoutDevLicense 1 -Type DWord

$manifest = (Resolve-Path (Join-Path $Layout 'AppxManifest.xml')).Path
$name = ([xml](Get-Content $manifest -Raw)).Package.Identity.Name
Add-AppxPackage -Register $manifest
$package = Get-AppxPackage $name
if (-not $package -or $package.Status -ne 'Ok')
{
    throw "the package $name is not registered"
}
Write-Host "register: ok, $($package.PackageFullName)"

$shortcut = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Elephantus.lnk'
if (Test-Path $shortcut)
{
    Write-Host 'desktop shortcut: ok'
}
else
{
    Write-Host '::warning::the package made no desktop shortcut'
}

Remove-AppxPackage $package.PackageFullName
if (Get-AppxPackage $name)
{
    throw "the package $name is still there"
}
Write-Host 'remove: ok'
