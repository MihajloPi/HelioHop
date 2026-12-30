# HelioHop, the window program

HelioHop shows the predictions of P.533 on a map, in a chart and in tables.
It calculates again whenever you change something. The splash screen closes after 3
seconds, or when you click it or press Esc, Enter or Space.

![HelioHop](images/gui.png)

## Download

Get the program from the [releases](https://github.com/MihajloPi/HelioHop/releases).
The [Packages workflow](https://github.com/MihajloPi/HelioHop/actions/workflows/packages.yml)
also builds it after every change: open the newest run and look under **Artifacts**. You
need a GitHub account for that.

| File | System |
| --- | --- |
| `…-windows-x64-setup.exe` | Windows 10 or 11, with an installer |
| `…-windows-x64-portable.zip` | Windows 10 or 11, without installation. Keeps its settings in its own folder |
| `heliohop_…_amd64.deb` | Debian 12, Ubuntu 24.04 or newer: `sudo apt install ./FILE` |
| `…-linux-x64.tar.gz` | Other Linux systems. Unpack it and run `bin/HelioHop` |

The files also contain [heliohop-shell](shell.md), which works without a window, the command
line programs heliohop-cli and heliohop-noise, and the data. The Windows files have no
digital signature, so Windows can show a warning when you open them.

For the package for the Microsoft Store, see [microsoft_store.md](microsoft_store.md).

## Build

The program isn't part of the normal build, because CMake downloads some code
for it: [Dear ImGui](https://github.com/ocornut/imgui) (docking version),
[GLFW](https://www.glfw.org) and [stb_image](https://github.com/nothings/stb). You need Git and a graphics driver with OpenGL 3.2.

Windows:

```
cmake -S . -B build-gui -A x64 -DITURHFPROP_GUI=ON
cmake --build build-gui --config Release
build-gui\bin\Release\HelioHop.exe
```

Linux needs the headers of the window system first. On Debian and Ubuntu:

```bash
sudo apt install libgl-dev libwayland-dev libxkbcommon-dev xorg-dev
cmake -S . -B build-gui -DITURHFPROP_GUI=ON
cmake --build build-gui
build-gui/bin/HelioHop
```

The window has been used on Windows. On Linux, it has only been tested on a virtual
screen. It has not been tried on macOS.

## Windows

| Window | Contents |
| --- | --- |
| Settings | Bands, transmitter, receiver, and the date |
| Map | Coverage from the transmitter, night, sunrise and sunset line, flat or as a globe |
| Frequency and hour | Every hour from 2 to 30 MHz, with the MUF |
| Bands | Every hour on the bands that you chose |
| Hours | The SNR through the day on the band of the map |
| Details | All values for the chosen hour and frequency, and each hop |
| Vertical profile | The ionosphere from the side, with the path of the signal |

In **Frequency and hour**, the colours show the value for each hour and frequency. The red
line is the chosen frequency, and the red box is the chosen hour. The map and **Details**
show these. Click or drag in the chart to change them.

The other three lines are the MUF, the maximum usable frequency. A signal above it goes
through the ionosphere into space. The MUF changes from day to day:

| Line | Meaning |
| --- | --- |
| Dashes, MUF 10% | Only the best 10% of the days reach this frequency |
| Thick, MUF 50% | Half of the days reach it |
| Dots, MUF 90% | 90% of the days reach it, so frequencies below it are the safest |

Drag the tab of a window to dock it somewhere else, or out of the main window. The
**View** menu opens closed windows, and **Put all windows back** restores the layout.

## Bands

Click the amateur and broadcast bands that you want in **Settings**, and click again to
remove them. Under **Other frequencies**, write one or more frequencies from 1.6 to
30 MHz and press Enter. The Bands window and the vertical profile show only these.

The map, Hours and Details show one frequency at a time: the one with the outline. The
newest band you click becomes that one, or choose it next to **On the map**.

## Time and animation

**Settings > Date and Sun** has the time and the animation:

- **Clock** is UTC or the local time of your computer. It changes all windows. The
  program still calculates in UTC.
- **Date** opens a calendar. Write the time next to it, such as 18:30. **Now** goes to the
  current date and time.
- **Start** and **Stop** set the dates and times of the animation, up to a year apart.
  They follow when you choose a date outside them. If you put the start after the
  stop, or the stop before the start, the other one moves too.
- **Speed** sets how fast the pictures follow each other.

The bar at the bottom moves the time through these days. **Play** shows how the bands
change from the start to the stop, and **Step** is the time between two pictures, from
1 minute to 1 day. Use 1 day to see how an hour changes through the seasons.

Before the animation starts, the program calculates the maps of all the hours and months
that it needs. The map shows the progress. If you change a setting while it plays, it
calculates them again.

P.533 predicts the median day of a month. All days of a month therefore have the same
prediction, and only the Sun, the Moon and the night change from day to day.

P.533 only has whole hours. Between them, the program interpolates the results and the
layers.

The icons of the Sun and the Moon are where each one is overhead, on all four maps. The
globe hides them when they are behind it. The Moon shows its phase, as seen from the
northern half of the Earth. Point at an icon to read more. The Moon has no effect on the
prediction.

## Sunspots and NOAA

**Sunspots > From NOAA** takes the smoothed sunspot number of each month from NOAA's
[Space Weather Prediction Center](https://www.spaceweather.gov/): the observed number for
past months, and NOAA's prediction up to 2030. The program downloads the data with `curl`
when it is more than 6 hours old, and keeps it in the folder `noaa` next to the
settings. Without a connection it uses the last data. **Update** downloads it at once.

NOAA uses the scale of sunspot numbers since 2015. P.533 needs the old one, so the program
multiplies them by 0.6, as [ITU-R P.371-9](https://www.itu.int/rec/R-REC-P.371/en)
recommends.

For days about a month around today, you also see the solar flux and the A and Kp indices.
These don't change the prediction, because P.533 has no place for them. During a
geomagnetic storm, the bands can be worse than predicted.

**Own number** turns this off. Enter the number on the old scale. The program then doesn't
contact NOAA.

On the map, drag to move or turn it, and use the wheel to zoom. Click to put the
receiver there. The right button can also move the transmitter. In the other
windows, click to choose the hour and the frequency.

The map has four projections:

| Projection | Use |
| --- | --- |
| Flat | The whole world, with north at the top |
| Globe | The Earth from space |
| Azimuthal, equal distance | The right direction and distance to every place |
| Azimuthal, equal area | The right direction, and areas that you can compare |

The azimuthal maps have the transmitter in the middle, so a straight line from there
is the short path. The numbers around them are bearings from north. If you drag the
map, they belong to the new middle.

## Vertical profile

This window shows a slice of the atmosphere from the transmitter to the receiver.
Choose **To** and write a place, or right-click a place on the map, to see a slice in
any other direction. The map then shows that slice too. **Long path** also applies.

![The vertical profile](images/gui_profile.png)

- **The chosen bands** draws one ray for each of your bands that arrives at the end. The buttons name the hops, for example 2F2 for two hops from the F2 layer.
  Point at a button to highlight its ray, or click it to choose that frequency.
- **One band at many angles** draws rays from 3 to 87 degrees. Those that leave
  the Earth are grey. The red line is the skip zone, where no ray comes down.

The colours are those of the map: the rays and the strip on the ground show what
P.533 predicts. The dashed line is the peak of the F2 layer.

Each layer of the ionosphere is a band with its own colour. The row above the picture
names them, with their critical frequencies in MHz at the transmitter and at the other
end:

| Day | Night | Height |
| --- | --- | --- |
| D, which absorbs the signal | Gone | 60 to 90 km |
| E1 and E2 | One E layer | 90 to 150 km |
| F1 and F2 | One F layer | Above 150 km |

They change where the Sun is 6 degrees below the horizon. The borders are
the usual limits of the layers, not a calculation. Only the F layers move with the F2
peak, which is often high near the magnetic equator. There, a gap separates F1 and F2.
P.533 has one E layer, so E2 has no value of its own. F1 has a value only when ITU-R P.1239
gives it a separate peak, which is seldom in winter.

P.533 doesn't trace rays, so the program does that itself, through layers made from
the foE, foF2 and M(3000)F2 of P.533 about every 100 km. A small correction gives the
rays the same MUF as P.533. They show a median day, without the ground wave, sporadic
E and scattered signals. P.533 can therefore give a frequency a good value although
no ray arrives, and its strongest hops in **Details** can be others. Heights are
drawn larger than distances.

The ground between the stations has no effect here. P.533 takes the same 2 dB for
each reflection from the ground, over sea and land. The [ground](#ground) only
changes the antennas at both ends.

## Styles

**View > Style** has five styles: Light, Dark, Vaporwave, Sci-fi and Amber
terminal. Each one has its own panels, map, colour scale and colours for FT8, CW,
RTTY and SSB. In each style, colour-blind readers can still tell the modes
apart.

**View > Colour scale** uses another scale with the same style. **Lines of an old
screen** turns off the lines of the Amber terminal. The last three styles also draw a
background behind the globe.

![The Vaporwave style](images/gui_vaporwave.png)

## Ground

The ground below a dipole, Yagi or vertical changes its gain. Choose poor, average or
good ground, or sea water, for each station. It matters most for a vertical on the
lower bands. Average ground is the default.

**ITU map** takes the ground from ITU's World Atlas of Ground Conductivities
(Rec. ITU-R P.832-4) at the place of the station. The map belongs to ITU, so the
program doesn't contain it. To get it, open **Tools > Map of the ground from ITU**:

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
- The dipole, Yagi and vertical stand over the [ground](#ground) that you choose.
  You can also load a VOACAP type 13 file.
- The map turns the receiving antenna towards the transmitter at every place.
- "Open modes" compares the median SNR in 2500 Hz with -20 dB for FT8, -10 dB for
  CW, -5 dB for RTTY and 10 dB for SSB. These are planning values, not limits from
  ITU.
- **Tools > Copy the results for a spreadsheet** copies the values for a spreadsheet.

## Options

| Option | Purpose |
| --- | --- |
| `--data FOLDER` | The folder with the coefficient files. Normally the program finds it |
| `--ini FILE` | Another settings file |
| `--screenshot FILE.bmp` | Saves a picture of the window and exits |

The settings are in `%APPDATA%\HelioHop\gui.ini` on Windows and in
`~/.config/heliohop/gui.ini` elsewhere. The portable version uses `settings.ini`
in its own folder, because `portable.txt` is there. Delete the settings file to
start again.
Up to 14.3-yt1gs.3, the program was called ITURHFPropGUI. HelioHop copies its settings
when it starts for the first time.
