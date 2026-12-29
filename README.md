<img src="packaging/heliohop.png" alt="HelioHop" width="160">

# HelioHop

See where your shortwave signal goes. Give it two places and your station, and it
predicts how strong the signal will be on each band, at every hour, and how often the
circuit will work. It works for amateur radio, broadcast listening and any other
frequency from 1.6 to 30 MHz.

![One day on 20 m: the coverage, the hops and the layers of the ionosphere](docs/images/day.gif)

The predictions come from two ITU-R Recommendations:

- **P.533-14**: performance of HF circuits (MUF, field strength, signal-to-noise
  ratio and reliability)
- **P.372**: radio noise (atmospheric, man-made and galactic)

> **This is version 14.3-yt1gs.5, a fork of ITU-R 14.3, and its results differ.**
> It isn't an ITU release. It corrects the time of day in several calculations, mainly
> the position of the Sun. On 80 and 40 m, signals now fade and return about an hour
> earlier. See the [changelog](CHANGELOG.md) and the
> [comparison with VOACAP](docs/comparison.md).

## HelioHop, the window program

Download it for Windows or Linux from the
[releases](https://github.com/MihajloPi/HelioHop/releases). There is an installer, a
portable `.zip`, a `.deb` and a `.tar.gz`.

![A tour of the program](docs/images/tour.gif)

[Watch the tour as a video](https://github.com/MihajloPi/HelioHop/releases/download/v14.3-yt1gs.5/HelioHop-tour.mp4)
(2 min 15 s, no sound).

- **Bands:** click amateur and broadcast bands, or add any frequencies.
- **Maps:** flat, globe or azimuthal, with the night and the sunrise line.
- **Animation:** play a day, a month or a year in steps from 1 day down to 1 minute, with the
  Sun and the Moon on the map.
- **Vertical profile:** the hops through the D, E1, E2, F1 and F2 layers, and the skip
  zone, to the receiver or any other place.
- **Results:** reliability, SNR, field strength, S-units, or which of FT8, CW, RTTY and
  SSB are open.
- **Stations:** locators or coordinates, several antennas, and the ground below them.
- **Styles:** Light, Dark, Vaporwave, Sci-fi and Amber terminal.

| | |
| --- | --- |
| ![Splash screen](docs/images/gui_splash.png) The splash screen | ![Open modes](docs/images/gui_modes.png) Which modes are open on 15 m |
| ![Globe](docs/images/gui_globe.png) Reliability on the globe, in the Dark style | ![Azimuthal map](docs/images/gui_scifi.png) SNR on an azimuthal map, in the Sci-fi style |

The [guide](docs/gui.md) explains every window and how to build the program.

## heliohop-shell, without a window

The same predictions in a terminal, for example over SSH or in a script. It is in the same
downloads.

```
heliohop> tx KN03xh
heliohop> rx IO91wm
heliohop> bands 40 20 bc31 14.074
heliohop> table
```

It also shows the hops, one band through the day and a map of the world. The
[guide](docs/shell.md) lists the commands.

## heliohop-cli, the command line program

It reads an input file and writes a report, for ITU's file formats and exact comparisons.

You need CMake 3.16 or later and a C++17 compiler.

Windows, with Visual Studio 2022 or its Build Tools:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
cd ITURHFProp\Bin
..\..\build\bin\Release\heliohop-cli.exe moscow_201805_10_31_B4.in my_test.out
```

Linux and macOS:

```bash
cmake -S . -B build
cmake --build build
cd ITURHFProp/Bin
../../build/bin/heliohop-cli moscow_201805_10_31_B4.in my_test.out
```

`my_test.out` now holds the predictions from Moscow to Birmingham for every second
hour, with a description of the columns at the top.

To predict your own circuit, copy the sample input file and change the locations,
time, frequency and power as described in [Input file](docs/input_file.md). Keep
the `ITURHFProp/Data` folder, because the program reads its data from there.

## Documentation

| Document | Contents |
| --- | --- |
| [Input file](docs/input_file.md) | Every setting, with its unit, limits and default |
| [Output](docs/output.md) | Command line options, report columns and return codes |
| [Window program](docs/gui.md) | HelioHop, with maps, charts and the vertical profile |
| [Shell program](docs/shell.md) | The commands of heliohop-shell, and scripts |
| [Comparison with VOACAP](docs/comparison.md) | Graphs and tables for 100 cities on eight bands |
| [heliohop-noise](docs/heliohop-noise.md) | The noise program and the figures of P.372 |
| [Library](docs/library.md) | Using P533 and P372 in your own C++ program |
| [Development](docs/development.md) | Source layout, code style, tests and known problems |
| [Changelog](CHANGELOG.md) | Release notes |

`man heliohop-cli` shows the manual page after installation on Linux and macOS.

## Building

The build creates three programs and two static libraries. They need no DLLs or
shared libraries of this project.

| Program or library | Purpose |
| --- | --- |
| `heliohop-cli` | Reads an input file, runs P.533 and writes a report |
| `heliohop-shell` | Predictions in a terminal, with typed commands |
| `heliohop-noise` | Calculates the P.372 noise for one place and time |
| `P533` | C++ library with the P.533 model |
| `P372` | C++ library with the P.372 model |

| Task | Command |
| --- | --- |
| 32-bit Windows build | `cmake -S . -B build32 -A Win32` |
| Run the tests | `ctest --test-dir build -C Release` |
| Install on Linux or macOS | `sudo cmake --install build` |

Installing copies the programs, libraries, headers and manual page, and puts the
data in `share/iturhfprop/data` under the installation prefix. The antenna
patterns in `ITURHFProp/Data/Antenna` are not installed.

## License

The ITURHFProp, P533 and P372 software has been developed collaboratively by
participants in ITU-R Study Group 3. It may be used by implementers in their
implementation of the Recommendation as well as in revisions of the specific
original Recommendation and in other ITU Recommendations, free from any
copyright assertions.

The software is provided “as is” WITH NO WARRANTIES, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO, THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
PARTICULAR PURPOSE AND NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS.

The ITU shall not be held liable in any event for any damages whatsoever
(including, without limitation, damages for loss of profits, business
interruption, loss of information, or any other pecuniary loss) arising out of
or related to use of the Software.
