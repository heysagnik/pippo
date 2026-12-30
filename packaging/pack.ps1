#Requires -Version 5.1
# Makes the Microsoft Store package, unsigned: the Store signs it.
#
#   pwsh packaging\pack.ps1 -Name <Package/Identity/Name> -Publisher <Package/Identity/Publisher> `
#        -PublisherDisplayName <Package/Properties/PublisherDisplayName>
#
# The three values are on Partner Center's "Product identity" page. Without them
# the package has placeholders: fine for a local try, refused by the Store.
# Needs the Windows SDK, Python with resvg-py==0.6.0, and, unless -Exe is given,
# what the build needs (README). Writes only under packaging\out.
param(
    [string]$Name = 'PLACEHOLDER.pippo',
    [string]$Publisher = 'CN=00000000-0000-0000-0000-000000000000',
    [string]$PublisherDisplayName = 'PLACEHOLDER PUBLISHER',
    # The name reserved in Partner Center.
    [string]$DisplayName = 'pippo',
    # A built pippo.exe to pack; built from the sources when left out.
    [string]$Exe
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$out = Join-Path $PSScriptRoot 'out'
$stage = Join-Path $out 'stage'

function Invoke-Native {
    $command, $rest = $args
    & $command @rest
    if ($LASTEXITCODE -ne 0) { throw "$command failed ($LASTEXITCODE)" }
}

function Find-SdkTool($tool) {
    $found = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\$tool" -ErrorAction SilentlyContinue |
        Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
    if (-not $found) { throw "$tool not found; install the Windows SDK" }
    $found.FullName
}

# The Store wants a first number above 0 and a last one of 0, so 0.1.1 is 1.1.1.0.
if ((Get-Content "$root\package.blood" -Raw) -notmatch '(?m)^\s*version:\s*"(\d+)\.(\d+)\.(\d+)') {
    throw 'no version in package.blood'
}
$version = '{0}.{1}.{2}.0' -f ([int]$Matches[1] + 1), $Matches[2], $Matches[3]

if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force "$stage\assets\fonts", "$stage\assets\store" | Out-Null

if ($Exe) {
    Copy-Item -LiteralPath $Exe "$stage\pippo.exe"
} else {
    Push-Location $root
    try { Invoke-Native blood build pippo.main -o "$stage\pippo.exe" } finally { Pop-Location }
    # Keep only the program from what the build wrote.
    Get-ChildItem $stage -File | Where-Object Name -ne 'pippo.exe' | Remove-Item
}
Copy-Item "$root\assets\fonts\*" "$stage\assets\fonts"
Copy-Item "$root\LICENSE", "$root\THIRD_PARTY_NOTICES.md" $stage
Copy-Item "$root\assets\tinyasr-LICENSE.txt" "$stage\assets"
Invoke-Native python "$PSScriptRoot\assets.py" "$stage\assets\store"

$manifest = Get-Content "$PSScriptRoot\AppxManifest.xml" -Raw
$values = @{ NAME = $Name; PUBLISHER = $Publisher; PUBLISHERDISPLAYNAME = $PublisherDisplayName; DISPLAYNAME = $DisplayName; VERSION = $version }
foreach ($key in $values.Keys) {
    $manifest = $manifest.Replace("@$key@", [Security.SecurityElement]::Escape($values[$key]))
}
[IO.File]::WriteAllText("$stage\AppxManifest.xml", $manifest)

# resources.pri is what lets Windows pick a logo by scale and size.
$makepri = Find-SdkTool 'makepri.exe'
$config = "$out\priconfig.xml"
Invoke-Native $makepri createconfig /cf $config /dq en-US /o
# One resources.pri, not one per scale.
$xml = [xml](Get-Content $config -Raw)
$split = $xml.SelectSingleNode('/resources/packaging')
if ($split) { [void]$xml.DocumentElement.RemoveChild($split) }
$xml.Save($config)
Invoke-Native $makepri new /pr $stage /cf $config /mn "$stage\AppxManifest.xml" /of "$stage\resources.pri" /o

$package = "$out\pippo-$version-x64.msix"
Invoke-Native (Find-SdkTool 'makeappx.exe') pack /o /d $stage /p $package
Write-Host "Packed $package"
if ($Name -like 'PLACEHOLDER*') { Write-Warning 'Placeholder identity: the Store will not accept this package.' }