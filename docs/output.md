# Running heliohop-cli and reading its output

```
heliohop-cli [options] input-file [output-file]
```

| Option | Effect |
| --- | --- |
| `-c` | Write a plain CSV file with a header line (RFC 4180), for spreadsheets and scripts |
| `-t` | Write only the results, without the header |
| `-s` | Silent: show only error messages |
| `-v` | Show the version |
| `-h` | Show help |

An existing output file is overwritten. Without an output file, the program
creates `RPTddmmyy-hhnnss.txt` in the `RptFilePath` folder, where the name holds
the date and time.

## Reports

A report starts with the input values and a numbered list of the columns. The
results follow, with one line for each month, hour, frequency and receiver
location. Every line starts with the month, the UTC hour and the frequency.

All times in the reports are UTC. The full dump also shows local times.

For most uses, start with these:

- `RPT_BCR`: the chance of reaching the required signal-to-noise ratio
- `RPT_SNR`: the median signal-to-noise ratio
- `RPT_BMUF` and `RPT_OPMUF`: the highest usable frequencies of the path

The signal-to-noise ratio is for the bandwidth in `Path.BW`. Other programs may
use another bandwidth: VOACAP uses 1 Hz, which gives a value 34.3 dB higher than
for 2700 Hz.

The model is less certain than the number of decimals suggests. The
[comparison with VOACAP](comparison.md) shows typical differences between two
prediction programs.

### Report columns

`RptFileFormat` selects the columns:

```
RptFileFormat "RPT_BMUF | RPT_SNR | RPT_BCR"
```

The order in the setting doesn't matter, because the report has a fixed order.

| Option | Columns |
| --- | --- |
| `RPT_D` | Path distance (km) |
| `RPT_DMAX` | Maximum hop distance and slant range (km) |
| `RPT_ELE` | Elevation angle |
| `RPT_RXLOCATION` | Receiver location |
| `RPT_BMUF` | Basic MUF (MHz) |
| `RPT_BMUFD` | Basic MUF exceeded on 50%, 90% and 10% of days (MHz) |
| `RPT_OPMUF` | Operational MUF (MHz) |
| `RPT_OPMUFD` | Operational MUF exceeded on 90% and 10% of days (MHz) |
| `RPT_N0_F2`, `RPT_N0_E` | Lowest-order F2 and E layer modes |
| `RPT_DOMMODE` | Dominant mode, for paths shorter than 7000 km |
| `RPT_E` | Field strength (dB(1 µV/m)) for the path length |
| `RPT_ESL` | Field strength of the short and long path methods, Es and El (dB(1 µV/m)) |
| `RPT_PR` | Median received power |
| `RPT_GRW` | Receiving antenna gain. Up to 7000 km it is the gain for the dominant mode; from 9000 km it is the largest gain at 0 to 8 degrees elevation |
| `RPT_NOISESOURCES` | Atmospheric, man-made and galactic noise (dB) |
| `RPT_NOISESOURCESD` | Deciles of the three noise sources (dB) |
| `RPT_NOISETOTAL` | Total noise (dB) |
| `RPT_NOISETOTALD` | Deciles of the total noise (dB) |
| `RPT_SNR` | Median signal-to-noise ratio (dB) |
| `RPT_SNRD` | Deciles of the signal-to-noise ratio (dB) |
| `RPT_SNRXX` | Signal-to-noise ratio (dB) reached on `Path.SNRXXp` percent of days |
| `RPT_SIR`, `RPT_SIRD` | Signal-to-interference ratio and its deciles (dB) |
| `RPT_BCR` | Basic circuit reliability (%) |
| `RPT_OCR` | Overall circuit reliability (%), without scattering |
| `RPT_OCRS` | Overall circuit reliability with scattering, and the probability of scattering (%) |
| `RPT_MIR` | Multimode interference ratio (%) |
| `RPT_RSN` | Digital modulation reliabilities RSN, RT and RF |
| `RPT_LONG` | Long path parameters: Gap, E0, fM, fL, Ly and K |
| `RPT_ALL` | All of the above |

### Full dump

`RPT_DUMPPATH`, used on its own, writes nearly every value of the calculation for
troubleshooting. The output is large. For paths over 9000 km, only a few of its
control points apply. The automatic file name starts with `PDD` instead of
`RPT`.

## Return codes

The program returns 0 if it succeeds, and also after `-h`, `-v` or an unknown
option. Otherwise it returns one of the codes below. If the input file doesn't
exist, it waits for Enter before it ends.

### heliohop-cli

| Code | Problem |
| --- | --- |
| 50 | The output file can't be opened |
| 52, 53 | The receiving (52) or transmitting (53) antenna file can't be used |
| 54 | Invalid `AntennaOrientation` |
| 55, 56 | Invalid transmitting (55) or receiving (56) bearing |
| 57, 58 | Invalid `RXGOS` (57) or `TXGOS` (58) |
| 59–62 | Invalid corner latitude: LL, LR, UL, UR |
| 63–66 | Invalid corner longitude: LL, LR, UL, UR |
| 67–70 | The corners don't form a rectangle: south, north, west, east side |
| 71–74 | A corner is on the wrong side of another one: LL, UL, LR, UR |
| 75 | No input file on the command line |
| 76 | The input file can't be opened |

### P533

| Code | Problem |
| --- | --- |
| 100–102 | Invalid year, month, hour |
| 103 | Invalid man-made noise |
| 104–108 | Data not loaded: foF2, M(3000)F2, DuD, Fam, foF2 variability |
| 109–112 | Invalid sunspot number, modulation, frequency, bandwidth |
| 113–115 | Invalid transmitter power, required SNR, required SIR |
| 116–120 | Invalid F0, T0, A, TW, FW |
| 121, 122 | Invalid transmitter (121) or receiver (122) location |
| 123, 124 | Missing receiving (123) or transmitting (124) antenna pattern |
| 125 | Invalid `SNRXXp` |
| 131–137 | Not enough memory |
| 138 | The antenna file can't be read |
| 139, 140 | `P1239-3 Decile Factors.txt` is missing (139) or invalid (140) |
| 141 | An ionospheric data file (`ionosNN.bin`) can't be opened |

### P372

| Code | Problem |
| --- | --- |
| 201 | A coefficient file (`COEFFnnW.txt`) can't be opened |
| 202–205, 207 | Not enough memory |
| 208 | `MakeNoiseOut.txt` can't be opened |

Codes 139, 141 and 201 usually mean that `DataFilePath` is wrong or has no slash
at the end.
