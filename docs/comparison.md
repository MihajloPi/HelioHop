# Comparison with VOACAP

VOACAP is the HF prediction program of the US agency NTIA. It uses a different
method from P.533, so a comparison can reveal mistakes that the
[sample tests](development.md#tests) can't find.

This comparison was made in December 2026 with voacapl 0.7.7, the Linux version of
VOACAP, running on the same computer. It covers 100 cities and 153,600 predictions
from each program.

**Main results:**

- On 80 and 40 m, the program was about one hour late before the
  [time correction](#time-correction). It now agrees with VOACAP to within a few
  minutes.
- Both programs agree on whether a band is open in 91% to 99.7% of the hours,
  depending on the band.
- Up to 3,000 km the MUF agrees closely. On longer paths, the basic MUF of P.533 is
  about 2 MHz lower on average.
- At midday on the low bands, VOACAP predicts a much deeper fade.

VOACAP is a prediction too, not a measurement, and both programs use the CCIR
maps of the ionosphere. Agreement doesn't prove that either one is right on the
air.

## Time correction

Up to version 14.3, the position of the Sun was calculated for one hour before the
requested hour. This delayed the daily absorption, which matters most on the low
bands.

![Time offset from VOACAP on each band, before and after the correction](images/voacap_time_offset.png)

| Band | Before (minutes) | After (minutes) |
| --- | --- | --- |
| 80 m | 63 later | 1 later |
| 40 m | 55 later | 1 earlier |
| 30 m | 2 earlier | 7 earlier |
| 20 m | 8 earlier | 10 earlier |
| 17 m | 9 earlier | 9 earlier |
| 15 m | 8 earlier | 8 earlier |
| 12 m | 14 earlier | 12 earlier |
| 10 m | 13 earlier | 13 earlier |

The offset is the shift that gives the best match between the two daily SNR
curves. The table shows the median for paths up to 9,000 km. The higher bands
depend mostly on the MUF, which already used the right hour.

![Daily SNR on 80 and 40 m in VOACAP and in P.533](images/voacap_daily_snr.png)

The midday fade is much deeper in VOACAP. The likely reason is its different
absorption method, but this hasn't been checked. It makes little difference to
these circuits, because the median SNR is below the required 10 dB in both.

## Band openings

A band counts as open when the median SNR is at least 10 dB in 2.7 kHz.

![Share of hours each band is open in VOACAP and in P.533](images/voacap_band_openings.png)

| Band | Open in VOACAP | Open in P.533 | Same result | Median SNR difference |
| --- | --- | --- | --- | --- |
| 80 m | 16.2% | 19.5% | 91.7% | 4.4 dB |
| 40 m | 27.6% | 28.4% | 91.0% | 2.9 dB |
| 30 m | 25.2% | 27.3% | 92.8% | 2.8 dB |
| 20 m | 14.5% | 18.0% | 95.3% | 2.7 dB |
| 17 m | 7.0% | 9.1% | 97.4% | 2.7 dB |
| 15 m | 4.0% | 5.1% | 98.6% | 2.9 dB |
| 12 m | 1.3% | 2.0% | 99.1% | 4.0 dB |
| 10 m | 0.4% | 0.6% | 99.7% | 4.8 dB |

- The SNR difference covers only the hours when VOACAP predicts more than -10 dB.
- The high agreement on 15 to 10 m mostly means that both programs predict a closed
  band.
- Above 7,000 km almost nothing is open with 100 W, so the comparison says little
  about the SNR there.

## MUF

![MUF of VOACAP and P.533 for three ranges of distance](images/voacap_muf.png)

| Distance | Average difference of the basic MUF | Average size of the difference |
| --- | --- | --- |
| Up to 1,000 km | +0.6 MHz | 0.6 MHz |
| 1,000 to 3,000 km | +0.6 MHz | 0.8 MHz |
| 3,000 to 7,000 km | -2.2 MHz | 2.4 MHz |
| 7,000 to 9,000 km | -1.6 MHz | 1.8 MHz |
| Over 9,000 km | -2.0 MHz | 2.1 MHz |

A positive difference means that P.533 is higher.

## Settings

| Setting | P.533 | VOACAP |
| --- | --- | --- |
| Paths | 200, from 343 to 18,332 km: each city to a random city, and to its nearest city on the list that wasn't already linked to it | Same |
| Times | March, June, September and December, 24 hours | Same |
| Sunspot number | 49 | 49 |
| Frequencies | 3.65, 7.1, 10.12, 14.2, 18.12, 21.2, 24.94 and 28.5 MHz | Same |
| Power | 100 W | 100 W |
| Antennas | Isotropic, 0 dBi | Isotropic, 0 dBi |
| Man-made noise | `RESIDENTIAL` | -145 dBW in 1 Hz at 3 MHz |
| Required SNR | 10 dB in 2.7 kHz | 44.3 dB in 1 Hz |
| Lowest angle | 3° | 3° |
| Method | P.533-14 | Method 30, CCIR maps, no sporadic E |

VOACAP gives the SNR for a bandwidth of 1 Hz. Subtract 34.3 dB to compare it with
a bandwidth of 2.7 kHz.

[`data/voacap_comparison.csv`](data/voacap_comparison.csv) has the open hours and
the agreement for every path and band.
