# Development

## Layout

| Folder | Contents |
| --- | --- |
| `include` | Public headers |
| `src/p372`, `src/p533` | The libraries |
| `src/iturhfprop`, `src/iturnoise` | The programs |
| `src/gui` | [HelioHop](gui.md), only built with `ITURHFPROP_GUI=ON`. The files without Dear ImGui are also part of heliohop-shell |
| `src/shell` | [heliohop-shell](shell.md) |
| `ITURHFProp/Data` | Coefficients, ionospheric maps and antenna patterns |
| `ITURHFProp/Bin` | Sample inputs and their reference outputs |
| `ITURHFProp/D1` | Comparison with the D1 measurements |
| `cmake` | The script that runs a test |
| `packaging` | Installer, portable `.zip`, `.deb` and `.tar.gz`, made by `.github/workflows/packages.yml` |
| `tools` | Developer utilities that are not part of the build |
| `docs`, `snap` | Documentation and the Snap package |

The source files of `src/p533` follow the sections of the Recommendation, and the
comments give the equation numbers. The calculation code stays close to the text
of the Recommendation on purpose, even where shorter code is possible.

## Code style

The C++ code follows the
[Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html), with
one exception: source files end in `.cpp` instead of `.cc`. The Python code
follows the
[Google Python Style Guide](https://google.github.io/styleguide/pyguide.html).

```
clang-format -i src/p533/geometry.cpp
yapf --style google -i tools/AtmosPlots/make_p372_figs.py
```

## Tests

```
ctest --test-dir build -C Release --output-on-failure
```

Each test runs one of the nine samples in `ITURHFProp/Bin` and compares the
report with the reference `.out` file, apart from the version and date lines.
GitHub Actions builds and tests every push on Linux, macOS and Windows.

The reference files come from this program, so the tests find unintended changes
but can't show that the results are right. A change that isn't meant to affect the
results must not change any reference output.

If a change is meant to affect the results:

1. Check the new values against the Recommendation or an independent calculation.
2. Copy the new files from `build/test-output` over the ones in `ITURHFProp/Bin`.
3. Describe the change in the changelog.

For a wider check, see the [comparison with VOACAP](comparison.md).

## Hours in the code

`path.hour` is an index from 0 to 23, and index 0 is 01 UTC. The ionospheric maps
use the same index. Add one and roll over (`(hour + 1) % 24`) to get the UTC hour,
for example to calculate the position of the Sun. Tables in local time need
`LocalTime()`.

## Known differences from the Recommendations

These come from the original ITU software and have not been changed:

- **Operational MUF:** the ratios of P.1240 for more than 30 dBW EIRP are never
  used, so the operational MUF is slightly too low for powerful stations.
- **Man-made noise given as a number:** the upper and lower deciles are swapped
  (`ManMadeNoise()` in `src/p372/noise.cpp`).
- **Time of the atmospheric noise:** two details of `src/p372/noise.cpp` and its call
  in `src/p533/p533.cpp` partly cancel each other:
  - `P533()` passes the hour index, which is one less than the UTC hour. This makes
    the noise one hour late.
  - `AtmosphericNoiseLT()` takes the value of a 4-hour block as exact at the start
    of the block. REC533 and VOACAP take it as exact in the middle. Compared with
    them, this makes the noise two hours early.

  Together, the noise should be about one hour early compared with VOACAP. On the
  paths of the [comparison](comparison.md), it was 45 minutes early on 80 m, 41 on
  40 m, 25 on 30 m and about the same on 20 m. Do not correct only the hour index:
  that moves the noise further from VOACAP. The ITU history mentions a correction
  to the time block and interpolation in 2022, so the second detail may be
  deliberate.

The world maps of atmospheric noise at 1 MHz were compared with Figures 13a to 36a
of P.372-18. On all 24 maps the median difference is less than 0.1 dB, and 95% of
the points are within 0.5 dB. The graphs of frequency dependence and variability
(b and c) were not compared.

## Comparison with the D1 measurements

`ITURHFProp/D1` compares predictions with the field strengths in data bank D1, as
described in ITU-R P.1148. Run the scripts in that folder:

| Step | Script | Result |
| --- | --- | --- |
| 1 | `d1_gen_list.py` | `D1.csv`, from `dbank_d1.txt` |
| 2 | `d1_input_files.py` | Input files in `in`, and `D1.bat` to run them |
| 3 | `d1_gen_comp.py` | The groups of measurements to combine |
| 4 | `d1_1148_00.py` | The predictions in `out`, compared with D1 |
| 5 | `d1_1148.py NAME` | The statistics of P.1148. `NAME` is used in the title |

Before step 2, change the paths of the program, data and reports in
`d1_input_files.py`. `d1_input_files_rec.py` does the same for the older REC533
program.

Known problems, which are older than the current layout:

- The scripts take the direction of the receiver's longitude from its latitude, so
  receivers in the western hemisphere get the wrong sign.
- `d1_1148_00.py` rewrites `D1Comp.csv` and then stops with an error at its header
  line. `d1_1148.py` works with the `D1Comp.csv` in the repository, so restore that
  file before step 5.

## Tools

| Tool | Purpose |
| --- | --- |
| `tools/noise_driver.cpp` | A minimal program that calls P372 |
| `tools/read_coeff` | Reads arrays from the `COEFFnnW.txt` files |
| `tools/download_ground_conductivity.py` | Downloads the [ground conductivities](#ground-conductivity-data) from ITU |
| `tools/AtmosPlots/make_p372_figs.py` | Draws the [P.372 figures](heliohop-noise.md#figures-of-p372) |
| `tools/AtmosPlots/parse_40deg.py` | Lists the atmospheric noise at 40° latitude from heliohop-noise output |
| `tools/AtmosPlots/read_coeff_files.py` | Prints the fakp table of the coefficient files |

### Ground conductivity data

ITU's World Atlas of Ground Conductivities (Rec. ITU-R P.832-4) is useful for
ground-wave calculations on longwave and mediumwave. heliohop-cli doesn't use it, but
[HelioHop](gui.md#ground) can. The
data belong to ITU, so this repository doesn't include them, and Git ignores their
folder. To download them (about 8 MB), run:

```
python tools/download_ground_conductivity.py
```

The file is saved as `ITURHFProp/Data/GroundConductivity/gc_mf.json`. If the script
can't reach ITU, choose **Download GeoJSON** on
[ITU's page](https://br-geoportal.itu.int/ITU-R/BR-GeoCatalogue/BR-GeoApi/collections/idwm/items/gcmf)
and save the file there under that name. Each area has its conductivity in mS/m in
`gnd_cond`. The sea has no areas.

The licence is CC BY-NC-ND 3.0 IGO: name ITU as the source, don't use the data
commercially, and don't share changed versions.

## Snap package

See [`snap/making_snaps.md`](../snap/making_snaps.md).
