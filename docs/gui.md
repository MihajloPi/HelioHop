# The window program

ITURHFPropGUI shows the predictions of P.533 on a map, in a chart and in tables.
It calculates again whenever you change something.

![ITURHFPropGUI](images/gui.png)

## Download

The [Packages workflow](https://github.com/MihajloPi/ITU-R-HF/actions/workflows/packages.yml)
builds the program after every change. Open the newest run and look under
**Artifacts**. You need a GitHub account for that.

| File | System |
| --- | --- |
| `…-windows-x64-setup.exe` | Windows 10 or 11, with an installer |
| `…-windows-x64-portable.zip` | Windows 10 or 11, without installation. Keeps its settings in its own folder |
| `iturhfprop_…_amd64.deb` | Debian 12, Ubuntu 24.04 or newer: `sudo apt install ./FILE` |
| `…-linux-x64.tar.gz` | Other Linux systems. Unpack it and run `bin/ITURHFPropGUI` |

The files also contain ITURHFProp, ITURNoise and the data. The Windows files have no
digital signature, so Windows can show a warning when you open them.

## Build

The program isn't part of the normal build, because CMake downloads two libraries
for it: [Dear ImGui](https://github.com/ocornut/imgui) (docking version) and
[GLFW](https://www.glfw.org). You need Git and a graphics driver with OpenGL 3.2.

Windows:

```
cmake -S . -B build-gui -A x64 -DITURHFPROP_GUI=ON
cmake --build build-gui --config Release
build-gui\bin\Release\ITURHFPropGUI.exe
```

Linux needs the headers of the window system first. On Debian and Ubuntu:

```bash
sudo apt install libgl-dev libwayland-dev libxkbcommon-dev xorg-dev
cmake -S . -B build-gui -DITURHFPROP_GUI=ON
cmake --build build-gui
build-gui/bin/ITURHFPropGUI
```

The window has been used on Windows. On Linux, it has only been tested on a virtual
screen. It has not been tried on macOS.

## Windows

| Window | Contents |
| --- | --- |
| Settings | Time, frequency, stations, antennas, power, noise and signal |
| Map | Coverage from the transmitter, night, sunrise and sunset line, flat or as a globe |
| Frequency and hour | Every hour from 2 to 30 MHz, with the MUF |
| Bands | Every hour on the amateur bands, the broadcast bands or your own frequencies |
| Hours | The SNR through the day at the chosen frequency |
| Details | All values for the chosen hour and frequency, and each hop |

Drag the tab of a window to dock it somewhere else, or out of the main window. The
**Windows** menu opens closed windows and resets the layout.

On the map, drag to move or turn it, and use the wheel to zoom. Click to put the
receiver there. The right button can also move the transmitter. In the other
windows, click to choose the hour and the frequency.

## Styles

The **Style** menu has five styles: Light, Dark, Vaporwave, Sci-fi and Amber
terminal. Each one has its own panels, map, colour scale and colours for FT8, CW,
RTTY and SSB. In each style, colour-blind readers can still tell the modes
apart.

**Style > Colour scale** uses another scale with the same style. **Screen effects**
turns off the lines of the Amber terminal. The last three styles also draw a
background behind the globe.

![The Vaporwave style](images/gui_vaporwave.png)

## Ground

The ground below a dipole, Yagi or vertical changes its gain. Choose poor, average or
good ground, or sea water, for each station. It matters most for a vertical on the
lower bands. Average ground is the default.

**ITU map** takes the ground from ITU's World Atlas of Ground Conductivities
(Rec. ITU-R P.832-4) at the place of the station. The map belongs to ITU, so the
program doesn't contain it. To get it, open **Data > ITU map of the ground**:

- Choose **Accept the licence and download**. This needs the program `curl`, which is
  part of Windows and macOS.
- Or download the GeoJSON file from
  [ITU's page](https://br-geoportal.itu.int/ITU-R/BR-GeoCatalogue/BR-GeoApi/collections/idwm/items/gcmf),
  then drop it on the window or import it by its path.

The licence is CC BY-NC-ND 3.0 IGO: name ITU as the source, don't use the map
commercially, and don't share changed versions. The program keeps the map next to its
settings, as `ground_conductivity.json`. **Remove the map** deletes that file.

The map was made for medium waves, so on shortwave it is only a guide. It has no
permittivity, so the program estimates that from the conductivity. A place up to
30 km off the coast has the ground of the coast.

## Good to know

- Locations are Maidenhead locators (`JN36bf`) or coordinates (`46.22, 6.13`).
- The frequency can be anything from 1.6 to 30 MHz.
- The sunspot number is on the old scale that P.533 uses. Multiply numbers
  published since 2015 by 0.6.
- The dipole, Yagi and vertical stand over the [ground](#ground) that you choose.
  You can also load a VOACAP type 13 file.
- The map turns the receiving antenna towards the transmitter at every place.
- "Open modes" compares the median SNR in 2500 Hz with -20 dB for FT8, -10 dB for
  CW, -5 dB for RTTY and 10 dB for SSB. These are planning values, not limits from
  ITU.
- **Results > Copy the table of bands** copies the values for a spreadsheet.

## Options

| Option | Purpose |
| --- | --- |
| `--data FOLDER` | The folder with the coefficient files. Normally the program finds it |
| `--ini FILE` | Another settings file |
| `--screenshot FILE.bmp` | Saves a picture of the window and exits |

The settings are in `%APPDATA%\ITURHFProp\gui.ini` on Windows and in
`~/.config/iturhfprop/gui.ini` elsewhere. The portable version uses `settings.ini`
in its own folder, because `portable.txt` is there. Delete the settings file to
start again.
