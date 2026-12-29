# heliohop-shell, HelioHop in a terminal

heliohop-shell gives the predictions of [HelioHop](gui.md) without a window, for example
over SSH or in a script. It needs no graphics. The calculations are the same.

Start it, answer the questions of `setup`, then ask for results:

```
heliohop> setup
heliohop> table
heliohop> map 20
heliohop> quit
```

`help` lists all commands. The start of a command is enough, so `ta` means `table`. `quit`
saves the settings for the next time.

## Settings

| Command | Example |
| --- | --- |
| `tx`, `rx` | `tx KN03xh` or `rx 51.52, -0.13` |
| `power` | `power 400`, in watts |
| `antenna` | `antenna tx yagi 18`, `antenna rx vertical`, `antenna tx file PATH` |
| `heading` | `heading 120` or `heading receiver` |
| `ground` | `ground tx sea`. The kinds are poor, average, good, sea and map |
| `noise` | `noise quiet rural` |
| `mode` | `mode ft8`. The modes are ssb, cw, rtty, ft8 and am |
| `bandwidth`, `snr` | `bandwidth 1000` in Hz and `snr 5` in dB, instead of those of the mode |
| `path` | `path long` |
| `bands` | `bands 40 20 bc31 14.074` |
| `date`, `time`, `now` | `date 2027-01-15`, `time 18:30` |
| `clock` | `clock local` or `clock utc` |
| `sunspots` | `sunspots noaa`, or `sunspots 49` for your own R12 on the old scale |
| `show` | Shows all settings |

In `bands`, a whole number is an amateur band in metres when there is one, so `20` is the
20 m band. `bc31` is the 31 m broadcast band. Numbers with a point are MHz, and so are
those with `MHz` after them.

The program follows the clock of the computer until you give a date or a time.

## Results

| Command | Shows |
| --- | --- |
| `hour` | All bands at the chosen time, and the MUF |
| `table [VALUE]` | All bands through the day |
| `day [BAND]` | One band through the day |
| `hops [BAND]` | The direction, the angle, the noise and each hop |
| `map [BAND] [VALUE]` | The coverage of the world |
| `export FILE.csv` | Writes all bands and hours to a file, in UTC |

VALUE is `reliability`, `snr`, `field`, `s` (S-units) or `modes`. Without a band, the
program takes the middle one of `bands`.

`table`, `day` and `map` use colours. `color off` or the environment variable `NO_COLOR` turns
them off. The table then shows only numbers, and the map shows a digit for each colour.

## Scripts

Give each command as one argument. The program runs them and ends:

```bash
heliohop-shell --fresh "tx KN03xh" "rx IO91wm" "date 2027-01-15" "sunspots 49" \
  "bands 40 20 15" "export january.csv"
```

It also reads commands from a file: `heliohop-shell --fresh < commands.txt`. Lines that
start with `#` are comments.

A script stops at the first mistake with the return code 1. Scripts use the saved settings but
don't change them. With `--fresh` they start from the defaults instead, so the
results don't depend on what you saved.

| Option | Purpose |
| --- | --- |
| `--data FOLDER` | The folder with the coefficient files. Normally the program finds it |
| `--settings FILE` | Another settings file |
| `--fresh` | Starts with the defaults |
| `--help` | Shows the options and the commands |

## Files

The settings are in `shell.txt`, in the folder of
[HelioHop's settings](gui.md#options). The two programs keep separate settings, but share
the data from NOAA and ITU's map of the ground. `sunspots noaa` downloads NOAA's data
with `curl` when it is more than 6 hours old, and `update` downloads it at once. With your
own number, the program doesn't contact NOAA. `groundmap` explains how to get ITU's map.

For the reports of ITU's software, with every parameter of P.533, use
[heliohop-cli](output.md).
