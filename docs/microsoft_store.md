# Package for the Microsoft Store

The script `packaging/msix/make_msix.ps1` makes an MSIX package with HelioHop,
heliohop-shell, heliohop-cli, heliohop-noise and the data. The Store signs the
package, so programs installed from it show no SmartScreen warning.

ITU's ground conductivity map is never in the package. Users download it in the
program.

## Make the package

You need Visual Studio, the Windows SDK, CMake and Git. In PowerShell:

```powershell
cmake -S . -B build-msix -A x64 -DITURHFPROP_GUI=ON "-DCMAKE_INSTALL_BINDIR=." `
  "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded" -DUSE_MSVC_RUNTIME_LIBRARY_DLL=OFF
cmake --build build-msix --config Release
powershell -ExecutionPolicy Bypass -File packaging\msix\make_msix.ps1 `
  -Name "NAME" -Publisher "CN=PUBLISHER" -PublisherName "PUBLISHER NAME"
```

The three values are in [Partner Center](https://partner.microsoft.com/dashboard),
on the page "Product identity" of the app, after you reserve its name. Copy them
exactly: the Store refuses a package with other values.

| Option | Value in Partner Center |
| --- | --- |
| `-Name` | Package/Identity/Name |
| `-Publisher` | Package/Identity/Publisher |
| `-PublisherName` | Package/Properties/PublisherDisplayName |

The package is `build-msix\packages\HelioHop-…-store.msix`. Without the three
values, the script makes `…-test.msix`, which is only for checking.

Upload the package without a signature. Windows doesn't install it by double-click
until the Store has signed it.

The version comes from `src/p533/p533.cpp`: 14.3-yt1gs.5 becomes 14.3.5.0. Each
new upload needs a higher version.

## runFullTrust

Partner Center asks why the app needs the capability `runFullTrust`. For example:

> HelioHop is a normal C++ desktop program (Win32 and OpenGL), packaged as MSIX. It
> needs runFullTrust to run as a desktop program. It doesn't need administrator
> rights, and it installs no services or drivers.

## Differences from the installer

- Windows keeps the settings in the app's private folder and deletes them with the app.
- The commands `heliohop-shell`, `heliohop-cli` and `heliohop-noise` work in any
  terminal.
- Windows 10 version 1809 or newer is required.
