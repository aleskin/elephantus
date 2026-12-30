# Packs the unpacked Windows release into a package for Microsoft Store (CEL-00185). The Store signs it;
# unsigned, it installs nowhere else. Needs MakeAppx and MakePri from the Windows SDK.
#   package-msix.ps1 -Files dist\elephantus-0.1.3-windows-x86_64 -Out elephantus.msix [-Sdk folder]
# The folder of the package stays next to it, <Out>.files, for check-msix.ps1.
param(
    [Parameter(Mandatory)][string]$Files,
    [Parameter(Mandatory)][string]$Out,
    [string]$Sdk
)
$ErrorActionPreference = 'Stop'

function Invoke-Tool($name, $arguments)
{
    & (Join-Path $Sdk $name) @arguments
    if ($LASTEXITCODE -ne 0)
    {
        throw "$name failed (code $LASTEXITCODE)"
    }
}

if (-not $Sdk)
{
    $tool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\makeappx.exe" |
        Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
    if (-not $tool)
    {
        throw 'no makeappx.exe: install the Windows SDK or pass -Sdk'
    }
    $Sdk = $tool.DirectoryName
}

$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$store = Join-Path $root 'packaging/windows/store'
$identity = Get-Content (Join-Path $store 'identity.json') -Raw | ConvertFrom-Json
if ($identity.publisher -like 'CN=00000000-*')
{
    Write-Warning 'identity.json is not filled in yet (Partner Center, Product identity): the Store will refuse this package'
}
$version = [version](Get-Content (Join-Path $root 'Makefile.version') -Raw).Trim()
if ($version.Major -eq 0)
{
    throw "the Store takes versions from 1.0.0 on, Makefile.version says $version"
}
$storeVersion = "$version.0"

$layout = "$Out.files"
if (Test-Path $layout)
{
    Remove-Item -Recurse -Force $layout
}
Copy-Item -Recurse $Files $layout
Copy-Item -Recurse (Join-Path $store 'images') $layout
Copy-Item (Join-Path $root 'packaging/windows/elephantus.ico') $layout
$manifest = Get-Content (Join-Path $store 'AppxManifest.xml') -Raw
$values = @{
    '@NAME@' = $identity.name
    '@PUBLISHER@' = $identity.publisher
    '@PUBLISHER_NAME@' = $identity.publisherDisplayName
    '@VERSION@' = $storeVersion
}
foreach ($key in $values.Keys)
{
    $manifest = $manifest.Replace($key, [Security.SecurityElement]::Escape($values[$key]))
}
Set-Content (Join-Path $layout 'AppxManifest.xml') $manifest -Encoding utf8

# resources.pri tells Windows which picture is for which size.
# Only the pictures: the names of the game's own files are not for it to read.
$pictures = "$Out.images"
New-Item -ItemType Directory -Force $pictures | Out-Null
Copy-Item -Recurse -Force (Join-Path $store 'images') $pictures
$config = "$Out.priconfig.xml"
Invoke-Tool 'makepri.exe' @('createconfig', '/cf', $config, '/dq', 'en-US', '/pv', '10.0.0', '/o')
# One resources.pri for everything: by default the tool splits it for a bundle.
$xml = [xml](Get-Content $config -Raw)
$xml.SelectNodes('/resources/packaging') | ForEach-Object { [void]$_.ParentNode.RemoveChild($_) }
$xml.Save((Resolve-Path $config).Path)
Invoke-Tool 'makepri.exe' @('new', '/pr', $pictures, '/cf', $config, '/in', $identity.name,
    '/of', (Join-Path $layout 'resources.pri'), '/o')
Remove-Item $config
Remove-Item -Recurse -Force $pictures
Invoke-Tool 'makeappx.exe' @('pack', '/d', $layout, '/p', $Out, '/o')
Write-Host "$Out (version $storeVersion)"
