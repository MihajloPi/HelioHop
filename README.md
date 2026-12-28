# ITURHFProp

HF propagation prediction and radio noise software from ITU-R Working Party 3L.
Give it two places, a time, a frequency and your station, and it predicts how
strong the signal will be and how often the circuit will work.

It implements two ITU-R Recommendations:

- **P.533-14**: performance of HF circuits (MUF, field strength, signal-to-noise
  ratio and reliability)
- **P.372**: radio noise (atmospheric, man-made and galactic)

> **This is version 14.3-yt1gs.2, a fork of ITU-R 14.3, and its results differ.**
> It corrects the time of day in several calculations, mainly the position of the
> Sun. On 80 and 40 m, signals now fade and return about an hour earlier. See the
> [changelog](CHANGELOG.md) and the [comparison with VOACAP](docs/comparison.md).

![Time offset from VOACAP on each band, before and after the correction](docs/images/voacap_time_offset.png)

## Quick start

You need CMake 3.16 or later and a C++17 compiler.

Windows, with Visual Studio 2022 or its Build Tools:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
cd ITURHFProp\Bin
..\..\build\bin\Release\ITURHFProp.exe moscow_201805_10_31_B4.in my_test.out
```

Linux and macOS:

```bash
cmake -S . -B build
cmake --build build
cd ITURHFProp/Bin
../../build/bin/ITURHFProp moscow_201805_10_31_B4.in my_test.out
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
| [Window program](docs/gui.md) | ITURHFPropGUI, an optional program with a map and charts |
| [Comparison with VOACAP](docs/comparison.md) | Graphs and tables for 100 cities on eight bands |
| [ITURNoise](docs/iturnoise.md) | The noise program and the figures of P.372 |
| [Library](docs/library.md) | Using P533 and P372 in your own C++ program |
| [Development](docs/development.md) | Source layout, code style, tests and known problems |
| [Changelog](CHANGELOG.md) | Release notes |

`man ITURHFProp` shows the manual page after installation on Linux and macOS.

## Building

The build creates two programs and two static libraries. They need no DLLs or
shared libraries of this project.

| Program or library | Purpose |
| --- | --- |
| `ITURHFProp` | Reads an input file, runs P.533 and writes a report |
| `ITURNoise` | Calculates the P.372 noise for one place and time |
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
