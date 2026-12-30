# Tries the installer on a real Windows (CEL-00183): installs, upgrades, compares every file with the
# unpacked release, looks for the shortcuts, uninstalls. Removes an installed Elephantus.
#   check-msi.ps1 -Msi game.msi -Upgrade newer.msi -Files unpacked-release
param(
    [Parameter(Mandatory)][string]$Msi,
    [Parameter(Mandatory)][string]$Upgrade,
    [Parameter(Mandatory)][string]$Files
)
$ErrorActionPreference = 'Stop'

$installed = Join-Path $env:LOCALAPPDATA 'Programs\Elephantus'
$shortcuts = @('Desktop', 'Programs') | ForEach-Object {
    Join-Path ([Environment]::GetFolderPath($_)) 'Elephantus.lnk'
}

function Invoke-Msi($action, $package)
{
    $path = (Resolve-Path $package).Path
    $log = Join-Path ([IO.Path]::GetTempPath()) 'elephantus-msi.log'
    $run = Start-Process msiexec -ArgumentList "$action `"$path`" /qn /l*v `"$log`"" -Wait -PassThru
    if ($run.ExitCode -ne 0)
    {
        Get-Content $log -Tail 60
        throw "msiexec $action failed (code $($run.ExitCode))"
    }
}

function Get-Hashes($folder)
{
    $root = (Resolve-Path $folder).Path
    Get-ChildItem $root -Recurse -File | ForEach-Object {
        "$([IO.Path]::GetRelativePath($root, $_.FullName)) $((Get-FileHash $_.FullName).Hash)"
    } | Sort-Object
}

function Assert-Installed($step)
{
    $difference = Compare-Object @(Get-Hashes $Files) @(Get-Hashes $installed)
    if ($difference)
    {
        $difference | Format-Table -AutoSize | Out-String | Write-Host
        throw "${step}: the installed files differ from the release"
    }
    foreach ($shortcut in $shortcuts)
    {
        if (-not (Test-Path $shortcut))
        {
            throw "${step}: no shortcut $shortcut"
        }
    }
    Write-Host "${step}: ok"
}

Invoke-Msi '/i' $Msi
Assert-Installed 'install'
Invoke-Msi '/i' $Upgrade
Assert-Installed 'upgrade'
Invoke-Msi '/x' $Upgrade
foreach ($left in @(Join-Path $installed 'circus_elephant.exe') + $shortcuts)
{
    if (Test-Path $left)
    {
        throw "uninstall: $left is still there"
    }
}
Write-Host 'uninstall: ok'
