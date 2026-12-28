# Input file

A heliohop-cli input file is a text file with one setting on each line: the name,
a space and the value. The settings can be in any order.

```
// 100 W on 14 MHz from Moscow to Birmingham
PathName "Moscow to Birmingham"
PathTXName "Moscow"
Path.L_tx.lat 55.75
Path.L_tx.lng 37.58
TXAntFilePath "ISOTROPIC"
PathRXName "Birmingham"
Path.L_rx.lat 52.49
Path.L_rx.lng -1.89
RXAntFilePath "ISOTROPIC"
Path.year 2018
Path.month 5
Path.hour 6,12,18,24
Path.SSN 10
Path.frequency 14.0
Path.txpower -10.0
Path.BW 2700.0
Path.SNRr 10.0
Path.SNRXXp 90
Path.ManMadeNoise "RESIDENTIAL"
RptFileFormat "RPT_BMUF | RPT_SNR | RPT_BCR"
NW.lat 52.49
NW.lng -1.89
SE.lat 52.49
SE.lng -1.89
DataFilePath "../Data/"
```

Rules for the format:

- Text values, including paths, are in double quotes.
- Lines that start with `//` or two spaces are ignored.
- A line can have at most 254 characters.
- End the last line with a line break. Otherwise the program ignores it.
- Relative paths start from the folder where you run the program.

## Circuit

| Setting | Value | Default |
| --- | --- | --- |
| `PathName` | Name of the circuit | `Path Data` |
| `PathTXName`, `PathRXName` | Names of the transmitter and receiver | `Transmitter`, `Receiver` |
| `Path.L_tx.lat`, `Path.L_rx.lat` | Latitude in decimal degrees, -90 to 90. South is negative | 0 |
| `Path.L_tx.lng`, `Path.L_rx.lng` | Longitude in decimal degrees, -180 to 180. West is negative | 0 |
| `Path.SorL` | `"SHORTPATH"` or `"LONGPATH"`, the way around the Earth | `"SHORTPATH"` |

`Path.L_rx` only sets the direction of the antennas. The receiver location in the
calculation comes from the [receiver area](#receiver-area), so set both.

## Time and frequency

| Setting | Value | Default |
| --- | --- | --- |
| `Path.year` | 1900 to 2100 | 2022 |
| `Path.month` | 1 to 12, or a list such as `3,6,9` | None |
| `Path.hour` | UTC hour from 1 to 24, or a list | None |
| `Path.SSN` | 12-month smoothed sunspot number (R12) on the scale used before 2015, 1 to 311 (see below) | 99 |
| `Path.frequency` | 1 to 30 MHz, or a list of up to 32 frequencies. P.533 itself starts at 2 MHz | None |

Since 2015, SILSO and NOAA publish sunspot numbers on a new scale. The ionospheric
maps use the old one, so multiply a published number by 0.6, as
[ITU-R P.371-9](https://www.itu.int/rec/R-REC-P.371/en) recommends. For example,
enter 49 for a published value of 81.

An hour means that moment, not the hour that starts then: `Path.hour 12` predicts
12:00 UTC, and 24 is midnight.

Hours and frequencies outside these limits are skipped or stop the program, and
if no valid value is left, the report has no results and there is no warning.

## Signal and noise

| Setting | Value | Default |
| --- | --- | --- |
| `Path.txpower` | Transmitter power in dB relative to 1 kW, -30 to 60. 100 W is -10 and 1 kW is 0 | 0 |
| `Path.BW` | Receiver bandwidth, 0.005 to 3000000 Hz | None: always set it |
| `Path.SNRr` | Required signal-to-noise ratio in that bandwidth, -30 to 200 dB | 0 |
| `Path.SNRXXp` | Percentage of days for `RPT_SNRXX`, 1 to 99 | 99 |
| `Path.ManMadeNoise` | `"CITY"`, `"RESIDENTIAL"`, `"RURAL"`, `"QUIETRURAL"`, `"QUIET"` or `"NOISY"`, or a number (see below) | `"NOISY"` |
| `Path.Modulation` | `"ANALOG"` or `"DIGITAL"` | `"ANALOG"` |

A negative number without quotes in `Path.ManMadeNoise` sets the man-made noise
directly, and the atmospheric and galactic noise are not calculated.

These settings apply only to `"DIGITAL"`. Their default is 0.

| Setting | Value |
| --- | --- |
| `Path.SIRr` | Required signal-to-interference ratio, -30 to 200 dB |
| `Path.A` | Required amplitude ratio, 0 to 1000 dB |
| `Path.TW` | Time window, 0 to 50 ms |
| `Path.FW` | Frequency window, 0 to 1000 Hz |
| `Path.T0` | Time spread at -10 dB, 0 to 1000 ms |
| `Path.F0` | Frequency dispersion at -10 dB, 0 to 1000 Hz |

## Antennas

| Setting | Value | Default |
| --- | --- | --- |
| `TXAntFilePath`, `RXAntFilePath` | `"ISOTROPIC"` or the path of an antenna file | None: always set them |
| `TXGOS`, `RXGOS` | Gain in dB, up to 60, of an `"ISOTROPIC"` antenna. Not used with antenna files | 0 |
| `AntennaOrientation` | `"TX2RX"` points the antennas at each other. `"MANUAL"` or `"ARBITRARY"` uses the bearings below | `"TX2RX"` |
| `TXBearing`, `RXBearing` | Direction of the main beam in degrees from north, 0 to 360 | 0 |

Antenna files are VOACAP patterns of type 11, 13 or 14. The program reads the
type from the fourth line of the file, so the file name doesn't matter. Only
type 13 has a direction; types 11 and 14 are the same in every direction.

`ITURHFProp/Data/Antenna/T13 Files` has examples. Type 11 and 13 files hold the
pattern for one frequency and the program uses it for all frequencies, so use a
separate file for each band.

## Receiver area

The program calculates every point of a rectangle on the map. For a single
circuit, give all corners the coordinates of the receiver.

| Setting | Value |
| --- | --- |
| `NW.lat`, `NW.lng` | North-west corner |
| `SE.lat`, `SE.lng` | South-east corner |
| `latinc`, `lnginc` | Distance between points in degrees, above 0. The default is 1 |

You can also give all four corners as `LL` (lower left), `LR` (lower right), `UL`
(upper left) and `UR` (upper right), each with `.lat` and `.lng`. Don't mix the
two methods.

## Files and report

| Setting | Value | Default |
| --- | --- | --- |
| `DataFilePath` | Folder of the data files, **with a slash at the end** | `"."` |
| `RptFilePath` | Folder for the report if the command line has no output file, with a slash at the end | `"."` on Windows |
| `RptFileFormat` | The [report columns](output.md#report-columns), separated by <code>&#124;</code> | `"RPT_ALL"` |

The data folder is `ITURHFProp/Data`. It must contain `COEFF01W.txt` to
`COEFF12W.txt`, `ionos01.bin` to `ionos12.bin` and `P1239-3 Decile Factors.txt`.
