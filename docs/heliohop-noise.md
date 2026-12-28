# heliohop-noise

heliohop-noise calculates the radio noise of Recommendation ITU-R P.372. It has two
modes.

## Noise for one place and time

```
heliohop-noise month hour frequency latitude longitude man-made-noise data-path [print-flag]
```

For example, for January at 14 UTC on 1 MHz, at 40° N 165° E in a city:

```
heliohop-noise 1 14 1.0 40.0 165.0 0 "ITURHFProp/Data"
```

| Argument | Value |
| --- | --- |
| Month | 1 to 12 |
| Hour | 1 to 24, UTC |
| Frequency | 0.01 to 30 MHz |
| Latitude | -90 to 90 degrees. South is negative |
| Longitude | -180 to 180 degrees. West is negative |
| Man-made noise | 0 city, 1 residential, 2 rural, 3 quiet rural, 4 noisy, 5 quiet, or a negative number |
| Data path | The `ITURHFProp/Data` folder, **without a slash at the end** |
| Print flag | See below. The default is 1 |

A negative man-made noise value sets the noise directly. The atmospheric and
galactic noise are then not calculated.

| Print flag | Output |
| --- | --- |
| 0 | None |
| 1 | Detailed results on the screen |
| 2 | Detailed results in `MakeNoiseOut.txt` |
| 3 | Column descriptions and a CSV line |
| 4 | A CSV line only |

The results are in dB above kT₀B:

```
[FaA]  Noise Component (Atmospheric): 60.733
[DuA]  Upper Decile    (Atmospheric): 10.601
[DlA]  Upper Decile    (Atmospheric): 8.278
[FaM]  Noise Component    (Man-Made): 76.800
[DuM]  Upper Decile       (Man-Made): 11.000
[DlM]  Lower Decile       (Man-Made): 6.700
[FaG]  Noise Component    (Galactic): 52.000
[DuG]  Upper Decile       (Galactic): 2.000
[DlG]  Lower Decile       (Galactic): 2.000
[FamT] Noise                 (Total): 76.987
[DuT]  Upper Decile          (Total): 10.940
[DlT]  Lower Decile          (Total): 6.574
```

Two details of the output:

- `DlA` is the lower decile, although its label says "Upper Decile".
- The hour in the CSV line is one less than the hour you entered, 0 to 23.

A successful calculation returns 26, not 0. For an invalid month, hour,
frequency or location the program returns 101, and 107 if the data path doesn't
exist.

## Figures of P.372

With the data path as its only argument, heliohop-noise creates the data for Figures
13 to 36 of P.372:

```
heliohop-noise "ITURHFProp/Data"
```

It writes 72 CSV files to `P372_figures` in the current folder and returns 90.
The names are `x_NmHh.csv`, such as `a_1m0h.csv`:

- `x` is the part of the figure: `a` (world map), `b` (frequency dependence) or `c`
  (variability)
- `N` is the month: 1, 4, 7 or 10
- `H` is the start of the local time block: 0, 4, 8, 12, 16 or 20

Then run the Python script from the same folder to draw them:

```
pip install numpy pandas matplotlib cartopy
python tools/AtmosPlots/make_p372_figs.py
```

Adjust the path if your current folder isn't the main folder of the project. The
script saves each figure as SVG, PNG and PDF in `P372_figures`. Cartopy downloads
the coastlines the first time.

The figures differ from the published ones in three ways:

- They are labelled with months instead of northern hemisphere seasons.
- The maps run from 180° W to 180° E.
- The `c` figures don't include V_dm.
