# Using the libraries

P533 and P372 are static C++17 libraries. P533 uses P372, so link to P533 to get
both. The public headers are `p533.h`, `noise.h` (P372) and `common.h`.

If this project is a subfolder of yours, CMake sets the include path and links
P372 for you:

```cmake
add_subdirectory(ITU-R-HF)
target_link_libraries(my_program PRIVATE P533)
```

On Linux and macOS, you can also link to the installed libraries:

```bash
g++ -std=c++17 my_program.cpp -I/usr/local/include/iturhfprop -lp533 -lp372
```

## Example

This program predicts one circuit. Its argument is the data folder, with a slash
at the end.

```cpp
#include <cstdio>

#include "common.h"
#include "p533.h"

int main(int argc, char* argv[]) {
  if (argc != 2) return 1;
  char* data = argv[1];

  PathData path = {};
  if (AllocatePathMemory(&path) != kRtnAllocateP533Ok) return 1;

  path.year = 2018;
  path.month = 4;  // May: months start at 0
  path.hour = 11;  // 12 UTC: hours start at 0
  path.ssn = 10;
  path.frequency = 14.0;
  path.txpower = -10.0;  // 100 W
  path.bw = 2700.0;
  path.snrr = 10.0;
  path.snrxxp = 90;
  path.modulation = kAnalog;
  path.sorl = kShortPath;
  path.noise_p.man_made_noise = kResidential;
  path.l_tx = {55.75 * kDegToRad, 37.58 * kDegToRad};
  path.l_rx = {52.49 * kDegToRad, -1.89 * kDegToRad};
  IsotropicPattern(&path.a_tx, 0.0, true);
  IsotropicPattern(&path.a_rx, 0.0, true);

  int result = ReadP1239(&path, data);
  if (result == kRtnReadP1239Ok) {
    result = ReadIonParametersBin(path.month, path.fof2, path.m3kf2, data, true);
  }
  if (result == kRtnReadIonParaOk) {
    result = ReadFamDud(&path.noise_p, data, path.month);
  }
  if (result == kRtnReadFamdudOk) result = P533(&path);

  if (result == kRtnP533Ok) {
    std::printf("Basic MUF %.1f MHz, SNR %.1f dB, reliability %.0f%%\n",
                path.bmuf, path.snr, path.bcr);
  } else {
    std::printf("Error %d\n", result);
  }
  FreePathMemory(&path);
  return result == kRtnP533Ok ? 0 : 1;
}
```

## Steps

1. Set a `PathData` to zero and call `AllocatePathMemory()`.
2. Fill in the input members. `include/p533.h` describes every member. Locations
   and bearings are in radians.
3. Load the antennas with `IsotropicPattern()`, `ReadType11()`, `ReadType13()` or
   `ReadType14()`.
4. Load the data: `ReadP1239()` once, and `ReadIonParametersBin()` and
   `ReadFamDud()` again whenever the month changes.
5. Call `P533()` as often as you need, then read the results from the same
   `PathData`.
6. Call `FreePathMemory()`.

Each function has its own success code, such as `kRtnP533Ok`, and success is
never 0. The error codes are in [Output](output.md#return-codes).

heliohop-cli is a complete example. See `RunITURHFProp()` in
`src/iturhfprop/iturhfprop.cpp`.

## Useful functions

| Function | Purpose |
| --- | --- |
| `P533Version()`, `P372Version()` | Version numbers |
| `GreatCircleDistance()` | Distance between two locations (km) |
| `GreatCirclePoint()` | A point along the path between two locations |
| `Bearing()` | Bearing from one location to another (radians), for the short or long path |
| `GeomagneticCoords()` | Geomagnetic coordinates of a location |
| `InputDump()` | Prints the input values in a `PathData`, to check them |
| `MakeNoise()` | The P.372 noise for one place and time, without a `PathData` |

`MakeNoise()` takes its month and hour starting at 0, and its location in
degrees. It fills an array of 12 values in this order: FaA, DuA, DlA, FaM, DuM,
DlM, FaG, DuG, DlG, FamT, DuT, DlT. Its data path needs a slash at the end.

## Moving from the C DLLs

Earlier versions were C libraries, `P533.dll` and `P372.dll`. These things
changed:

- There are no DLLs, so programs can't load them at run time. That includes Excel
  macros that used the `__stdcall` functions.
- The functions have C++ linkage. To call them from C or another language, write a
  small `extern "C"` wrapper.
- Names follow the Google C++ Style Guide:

| Before | Now |
| --- | --- |
| `P533.h`, `Noise.h`, `Common.h` | `p533.h`, `noise.h`, `common.h` |
| `path.foF2`, `path.SSN`, `path.L_tx` | `path.fof2`, `path.ssn`, `path.l_tx` |
| `path.noiseP.ManMadeNoise` | `path.noise_p.man_made_noise` |
| `RTN_P533OK`, `D2R` | `kRtnP533Ok`, `kDegToRad` |
| `AtmosphericNoise_LT()` | `AtmosphericNoiseLT()` |

Input files, report formats and return codes are the same as before. The
predictions are not, because the time of day has been corrected: see the
[changelog](../CHANGELOG.md).

In a control point (`ControlPt`), `ltime` and the sunrise, noon and sunset times
are in UTC. Use `LocalTime()` to get the local mean time.
