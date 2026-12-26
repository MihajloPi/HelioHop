# ITURHFProp

HF propagation prediction and radio noise software from ITU-R Working Party 3L.
It implements two ITU-R Recommendations:

- **P.533-14**: performance of HF circuits (MUF, field strength, signal-to-noise
  ratio and reliability)
- **P.372**: radio noise (atmospheric, man-made and galactic)

| Program or library | Purpose |
| --- | --- |
| `ITURHFProp` | Command line program: reads an input file, runs P.533 and writes a report |
| `ITURNoise` | Command line program: calculates the P.372 noise for one place and time |
| `P533` | Static C++ library with the P.533 model |
| `P372` | Static C++ library with the P.372 model |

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

`my_test.out` now holds one line for each hour, with a description of the
columns at the top. To predict your own circuit, copy the sample input file and
edit it as described in [Input file](docs/input_file.md).

The programs need no DLLs or shared libraries of this project. An input file
finds the data through its `DataFilePath` setting, so keep the
`ITURHFProp/Data` folder.

## Documentation

| Document | Contents |
| --- | --- |
| [Input file](docs/input_file.md) | Every setting, with its unit, limits and default |
| [Output](docs/output.md) | Command line options, report columns and return codes |
| [ITURNoise](docs/iturnoise.md) | The noise program and the figures of P.372 |
| [Library](docs/library.md) | Using P533 and P372 in your own C++ program |
| [Development](docs/development.md) | Source layout, code style, tests and the D1 comparison |
| [Changelog](CHANGELOG.md) | Release notes |

`man ITURHFProp` shows the manual page after installation on Linux and macOS.

## Building

| Task | Command |
| --- | --- |
| 32-bit Windows build | `cmake -S . -B build32 -A Win32` |
| Run the tests | `ctest --test-dir build -C Release` |
| Install on Linux or macOS | `sudo cmake --install build` |

The tests run the sample inputs in `ITURHFProp/Bin` and compare the results with
the reference outputs beside them.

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
