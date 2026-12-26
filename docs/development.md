# Development

## Layout

| Folder | Contents |
| --- | --- |
| `include` | Public headers |
| `src/p372`, `src/p533` | The libraries |
| `src/iturhfprop`, `src/iturnoise` | The programs |
| `ITURHFProp/Data` | Coefficients, ionospheric maps and antenna patterns |
| `ITURHFProp/Bin` | Sample inputs and their reference outputs |
| `ITURHFProp/D1` | Comparison with the D1 measurements |
| `cmake` | The script that runs a test |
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

A change that isn't meant to affect the results must not change any reference
output.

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
| `tools/AtmosPlots/make_p372_figs.py` | Draws the [P.372 figures](iturnoise.md#figures-of-p372) |
| `tools/AtmosPlots/parse_40deg.py` | Lists the atmospheric noise at 40° latitude from ITURNoise output |
| `tools/AtmosPlots/read_coeff_files.py` | Prints the fakp table of the coefficient files |

## Snap package

See [`snap/making_snaps.md`](../snap/making_snaps.md).
