# Makes the MSIX package for the Microsoft Store. See docs/microsoft_store.md.
#
# Build first, with the static runtime:
#   cmake -S . -B build-msix -A x64 -DITURHFPROP_GUI=ON -DCMAKE_INSTALL_BINDIR=. `
#     -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DUSE_MSVC_RUNTIME_LIBRARY_DLL=OFF
#   cmake --build build-msix --config Release
#
# Name, Publisher and PublisherName come from "Product identity" in Partner
# Center. Without them the package is only for checking.
param(
  [string]$BuildFolder = "$PSScriptRoot\..\..\build-msix",
  [string]$Name,
  [string]$Publisher,
  [string]$PublisherName
)
$ErrorActionPreference = 'Stop'

$given = @($Name, $Publisher, $PublisherName | Where-Object { $_ }).Count
if ($given -ne 0 -and $given -ne 3) {
  throw 'Give all of -Name, -Publisher and -PublisherName, or none.'
}
$kind = 'store'
if ($given -eq 0) {
  $kind = 'test'
  $Name = 'HelioHop.Test'
  $Publisher = 'CN=HelioHop Test'
  $PublisherName = 'HelioHop Test'
}

$BuildFolder = (Resolve-Path $BuildFolder).Path
$source = (Resolve-Path "$PSScriptRoot\..\..").Path

# 14.3-yt1gs.5 becomes 14.3.5.0: the Store keeps the last number for itself.
$code = Get-Content "$source\src\p533\p533.cpp" -Raw
if ($code -notmatch 'P533Version\(\) *\{ *return "((\d+)\.(\d+)-yt1gs\.(\d+))"') {
  throw "Can't read the version in src/p533/p533.cpp"
}
$text = $Matches[1]
$version = "$($Matches[2]).$($Matches[3]).$($Matches[4]).0"

$bin = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\makeappx.exe" |
  Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
if (-not $bin) { throw 'Install the Windows SDK, which has makeappx.exe.' }
$makeappx = $bin.FullName
$makepri = Join-Path $bin.DirectoryName 'makepri.exe'

function Invoke-Tool([string]$tool, [string[]]$arguments) {
  $output = & $tool @arguments
  if ($LASTEXITCODE) {
    $output | Out-Host
    throw "$(Split-Path $tool -Leaf) failed: $LASTEXITCODE"
  }
}

$work = "$BuildFolder\msix"
$layout = "$work\layout"
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
New-Item -ItemType Directory $layout | Out-Null
Copy-Item "$PSScriptRoot\Assets" $layout -Recurse

$manifest = Get-Content "$PSScriptRoot\AppxManifest.xml.in" -Raw
$values = @{ NAME = $Name; PUBLISHER = $Publisher; VERSION = $version
             PUBLISHER_NAME = $PublisherName }
foreach ($key in $values.Keys) {
  $value = [Security.SecurityElement]::Escape($values[$key])
  $manifest = $manifest.Replace("@$key@", $value)
}
[IO.File]::WriteAllText("$layout\AppxManifest.xml", $manifest)

# The index of the logo sizes. Only the logos are in the folder now.
Invoke-Tool $makepri @('createconfig', '/cf', "$work\priconfig.xml", '/dq', 'en-US', '/o')
# Keep all sizes in one index, as there is only one package.
$config = [xml](Get-Content "$work\priconfig.xml" -Raw)
$packaging = $config.SelectSingleNode('//packaging')
if ($packaging) { [void]$packaging.ParentNode.RemoveChild($packaging) }
$config.Save("$work\priconfig.xml")
Invoke-Tool $makepri @('new', '/pr', $layout, '/cf', "$work\priconfig.xml",
  '/mn', "$layout\AppxManifest.xml", '/of', "$layout\resources.pri", '/o')

Invoke-Tool cmake @('--install', $BuildFolder, '--config', 'Release',
  '--component', 'Runtime', '--prefix', $layout)
foreach ($file in 'HelioHop.exe', 'heliohop-shell.exe', 'heliohop-cli.exe',
         'heliohop-noise.exe', 'share\iturhfprop\data\ionos12.bin') {
  if (-not (Test-Path "$layout\$file")) { throw "The build has no $file" }
}
# ITU's ground conductivity map must not be published.
if (Get-ChildItem $layout -Recurse | Where-Object { $_.Name -match 'conductivity|gc_mf' }) {
  throw 'The package must not contain the ground conductivity map.'
}

$packages = "$BuildFolder\packages"
New-Item -ItemType Directory -Force $packages | Out-Null
$package = "$packages\HelioHop-$text-windows-x64-$kind.msix"
Invoke-Tool $makeappx @('pack', '/d', $layout, '/p', $package, '/o')
Get-Item $package | Select-Object FullName, Length | Format-List
if ($kind -eq 'test') {
  Write-Warning 'This package is only for checking: the Store needs your own identity.'
}
