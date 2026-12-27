#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "p533.h"

static void ModeSort(Mode* modes[kMaxMds], int order[kMaxMds], int criteria);
static int NumberofModes(const PathData& path);
static double DigitalModulationSignalandInterferers(PathData* path,
                                                    int is[kMaxMds],
                                                    int ii[kMaxMds]);
static void EquatorialScattering(PathData* path, int is[kMaxMds]);
static double FindFlambdad(const ControlPt& cp);
static double FindFTl(const ControlPt& cp);

// Flags for digital reliability calculation
constexpr int kDominant = 0;
constexpr int kSoonest = 1;
constexpr int kNotIndex = 99;

// CircuitReliability() finds the basic circuit reliability, BCR, and the
// overall circuit reliability, OCR, for analog and digital systems.
//
//    The BCR is calculated as described in Table 1 ITU-R P.842-4.
//    The calculation is broken down into 11 steps. Many of the parameters
//    necessary for the computation have already been calculated elsewhere
//    in this project. The median available receiver power of the wanted
//    signal, which is Step 1 in Table 1 P.842-4, is calculated in the
//    subroutine MedianAvailableReceiverPower(). The subroutine
//    MedianAvailableReceiverPower() implements the calculation in P.533-12
//    Section 6 Median available receiver. Table 1 P.842-4 Steps 2, 5 and 8
//    are calculated in subroutine Noise() and summarized below.
//
//        P.842-4 Table 1 Step
//              2 Median noise factors for atmospheric, galactic and
//              man-made noise
//              5 Lower decile deviation of atmospheric, galactic and
//              Man-made noise
//              8 Upper decile deviation of atmospheric, galactic and
//              Man-made noise
//
//    This subroutine, CircuitReliability(), completes the remaining steps
//    in P.842-4 Table 1.
//
//    The simplified approximate BCR method from section 9 "BCR for digital
//    modulation systems" P.842-4 is determined from the three
//    probabilities:
//        i) Probability that the required signal-to-noise ratio, SN0, is
//        achieved
//        ii) Probability that the required time spread, T0, at a level of
//        -10 dB relative to the peak signal amplitude is not exceeded
//        iii) Probability that the required frequency dispersion f0 at a
//        level of -10 dB relative to the peak signal amplitude is not
//        exceeded
//
//    This subroutine also determines the overall circuit reliability, OCR,
//    via the method given in ITU-R P.P.842-4 Table 3 for digital systems.
//
//    This subroutine also determines the equatorial scattering occurrence
//    probability and then calculates the OCR in the presence of scattering
//
//      INPUT
//        PathData *path
//
//      OUTPUT
//        path->snr - Signal-to-noise ratio
//        path->du_sn - Upper decile deviation signal-to-noise ratio
//        path->dl_sn - Lower decile deviation signal-to-noise ratio
//        path->snrxx - Signal-to-noise ratio at the desired reliability
//        path->sir - Signal-to-interference ratio
//        path->du_si - Upper decile deviation signal-to-interference ratio
//        path->dl_si - Lower decile deviation signal-to-interference ratio
//        path->bcr - Basic circuit reliability
//        path->ocr - Overall circuit reliability without scattering
//        path->ocrs - Overall circuit reliability with scattering
//        path->mir - Multimode interference ratio
//        path->rsn - Probability that the required signal-to-noise ratio,
//          SN0, is achieved
//        path->rt - Probability that the required time spread, T0, is not
//          exceeded
//        path->rf - Probability that the required frequency dispersion is
//          not exceeded.
//
//        via DigitalModulationSignalandInterferers()
//        path->md_f2[].tau - F2 layer mode delay
//        path->md_e[].tau - E layer mode delay
//
//      SUBROUTINES
//        DigitalModulationSignalandInterferers()
//        GeomagneticCoords()
//        EquatorialScattering()
void CircuitReliability(PathData* path) {
  double x, y;  // Temps
  double s;
  double fbmufr;  // Frequency to basic MUF ratio
  double dusd;    // Signal upper decile deviation (day-to-day) (dB)
  double dlsd;    // Signal lower decile deviation (day-to-day) (dB)
  double dush;    // Signal upper decile deviation (hour-to-hour) (dB)
  double dlsh;    // Signal lower decile deviation (hour-to-hour) (dB)

  double dtu;    // Upper decile deviation of time spread (dB)
  double dtl;    // Lower decile deviation of time spread (dB)
  double dfu;    // Upper decile deviation of frequency spread (dB)
  double dfl;    // Lower decile deviation of frequency spread (dB)
  double dlih;   // Lower decile deviation of interference (dB)
  double duih;   // Upper decile deviation of interference (dB)
  double tm;     // Time spread
  double fm;     // Frequency spread
  double d;      // path distance
  double isum;   // Interference sum
  double isuml;  // Interference sum lower decile
  double isumu;  // Interference sum upper decile

  // NORM is an array of independent variables that give
  // the normal cdf from 0.5 to 0.99 in 0.01 increments
  // with a standard deviataion of one and mean zero
  double norm[50] = {
      0.0000000000, 0.0250689082, 0.0501535835, 0.075269862, 0.1004337206,
      0.1256613469, 0.1509692155, 0.1763741647, 0.201893479, 0.2275449764,
      0.2533471029, 0.2793190341, 0.3054807878, 0.331853346, 0.3584587930,
      0.3853204663, 0.4124631294, 0.4399131658, 0.467698799, 0.4958503478,
      0.5244005133, 0.5533847202, 0.5828415079, 0.612812991, 0.6433454057,
      0.6744897502, 0.7063025626, 0.7388468486, 0.772193213, 0.8064212461,
      0.8416212327, 0.8778962945, 0.9153650877, 0.954165253, 0.9944578841,
      1.036433391,  1.080319342,  1.12639113,   1.174986792, 1.226528119,
      1.281551564,  1.340755033,  1.405071561,  1.47579103,  1.554773595,
      1.644853625,  1.750686073,  1.880793606,  2.053748909, 2.326347874};

  int n;
  int ii[kMaxMds];  // Interfence mode indicies
  int is[kMaxMds];  // Signal mode indicies

  // Table 2 P.842-4
  double table2_ld[2][10] = {
      {8.0, 12.0, 13.0, 10.0, 8.0, 8.0, 8.0, 7.0, 6.0, 5.0},
      {11.0, 16.0, 17.0, 13.0, 11.0, 11.0, 11.0, 9.0, 8.0, 7.0}};
  double table2_ud[2][10] = {
      {6.0, 8.0, 12.0, 13.0, 12.0, 9.0, 9.0, 8.0, 7.0, 7.0},
      {9.0, 11.0, 12.0, 13.0, 12.0, 9.0, 9.0, 8.0, 7.0, 7.0}};

  int gt60deg;  // Index for greater than 60 degrees geomagnetic latitude
  int bmuf;     // Basic MUF index for P.842-4 Table 2

  Location geomag;  //

  // For readability
  NoiseParams noise_p = path->noise_p;

  // Begin BCR Calculation

  // Step 1: "Median available receiver power of wanted signal (dBW)"
  //    See MedianAvailableReceiverPower()

  // Step 2: Median noise factor for atmospheric noise, galactic and man-made
  // noise
  //    See Noise() [the P372 library]

  // Step 3: "Median resultant signal-to-noise ratio (dB) for bandwidth b (Hz)"
  // There is a difference between digial and analog modulation in how the
  // signal is found Once the signal is found for each modulation the BCR
  // calculation is identical
  if (path->modulation == kAnalog) {
    s = path->pr;
  } else {  // path->modulation == DIGITAL
    // The signal for digital modulation requires the calculation given in
    // ITU-R P.533-12 Section 10.2.3 Reliability prediction procedure.
    s = DigitalModulationSignalandInterferers(path, is, ii);
  }

  // Calculate the SNR
  path->snr = s -
              10.0 * std::log10(std::pow(10.0, (noise_p.fa_a / 10.0)) +
                                std::pow(10.0, (noise_p.fa_m / 10.0)) +
                                std::pow(10.0, (noise_p.fa_g / 10.0))) -
              10.0 * std::log10(path->bw) + 204;

  // Step 4 & 7: "Signal upper decile deviation (day-to-day) (dB)" & "Signal
  // lower decile deviation (day-to-day) (dB)"

  // Determine if the path crosses 60 degrees
  // From note 1 Table 2 P.842.4
  // If any point which "lies between control points located 1000 km from each
  // end of the path" crosses geomagnetic latitude 60 degrees then identify it.
  gt60deg = 0;  // 0 means less than 60 degrees
  if (path->distance > 2000.0) {
    // Note: There may be a degenerate case that looking at only three locations
    // may not determine correctly Check the mid-path
    GeomagneticCoords(path->cp[kMp].l, &geomag);
    if (geomag.lat >= 60.0 * kDegToRad)
      gt60deg = 1;  // 1 means a location is greater than 60 degrees
    // Check the control point 1000 km from the transmitter
    GeomagneticCoords(path->cp[kT1k].l, &geomag);
    if (geomag.lat >= 60.0 * kDegToRad)
      gt60deg = 1;  // 1 means a location is greater than 60 degrees
    // Check the control point 1000 km from the receiver
    GeomagneticCoords(path->cp[kR1k].l, &geomag);
    if (geomag.lat >= 60.0 * kDegToRad)
      gt60deg = 1;  // 1 means a location is greater than 60 degrees
  }

  // Find the basic MUF index to retrieve the values from P.842-4 Table 2
  fbmufr = path->frequency / path->bmuf;

  bmuf = 9;  // Initialize just in case

  if (0.8 >= fbmufr) {
    bmuf = 0;
  } else if ((0.8 < fbmufr) && (fbmufr <= 1.0)) {
    bmuf = 1;
  } else if ((1.0 < fbmufr) && (fbmufr <= 1.2)) {
    bmuf = 2;
  } else if ((1.2 < fbmufr) && (fbmufr <= 1.4)) {
    bmuf = 3;
  } else if ((1.4 < fbmufr) && (fbmufr <= 1.6)) {
    bmuf = 4;
  } else if ((1.6 < fbmufr) && (fbmufr <= 1.8)) {
    bmuf = 5;
  } else if ((1.8 < fbmufr) && (fbmufr <= 2.0)) {
    bmuf = 6;
  } else if ((2.0 < fbmufr) && (fbmufr <= 3.0)) {
    bmuf = 7;
  } else if ((3.0 < fbmufr) && (fbmufr <= 4.0)) {
    bmuf = 8;
  } else if (4.0 < fbmufr) {
    bmuf = 9;
  }

  // Deciles day-to-day
  dlsd = table2_ld[gt60deg][bmuf];
  dusd = table2_ud[gt60deg][bmuf];

  // Deciles hour-to-hour
  dush = 5.0;
  dlsh = 8.0;

  // Step 6: "Upper decile deviation of resultant signal-to-noise ratio (dB)"
  x = std::pow(10.0, (noise_p.fa_a / 10.0)) +
      std::pow(10.0, (noise_p.fa_m / 10.0)) +
      std::pow(10.0, (noise_p.fa_g / 10.0));
  y = std::pow(10.0, ((noise_p.fa_a - noise_p.dl_a) / 10.0)) +
      std::pow(10.0, ((noise_p.fa_m - noise_p.dl_m) / 10.0)) +
      std::pow(10.0, ((noise_p.fa_g - noise_p.dl_g) / 10.0));

  path->du_sn = std::sqrt(std::pow(10.0 * std::log10(x / y), 2) +
                          std::pow(dusd, 2) + std::pow(dush, 2));

  // Step 9: "Upper decile deviation of resultant signal-to-noise ratio (dB)"
  // The value in variable x can be reused from Step 6 above.
  y = std::pow(10.0, ((noise_p.fa_a + noise_p.du_a) / 10.0)) +
      std::pow(10.0, ((noise_p.fa_m + noise_p.du_m) / 10.0)) +
      std::pow(10.0, ((noise_p.fa_g + noise_p.du_g) / 10.0));

  path->dl_sn = std::sqrt(std::pow(10.0 * std::log10(y / x), 2) +
                          std::pow(dlsd, 2) + std::pow(dlsh, 2));

  // Step 11: "Basic circuit reliability for S/N >= or < S/Nr (%)"
  if (path->snr >= path->snrr) {
    path->bcr = Min(
        130.0 - 80.0 / (1.0 + ((path->snr - path->snrr) / path->dl_sn)), 100.0);
  } else {  // (SNR < path->snrr)
    path->bcr = Max(
        80.0 / (1.0 + ((path->snrr - path->snr) / path->du_sn)) - 30.0, 0.0);
  }

  // End of BCR Calculation

  // Begin simplified approximate BCR calculation for digital modulation systems

  // The following calculation is based on a method found in ITU-R P.842-4
  // Section 9: "BCR for digital modulation systems".

  if ((path->modulation == kDigital) &&
      ((path->t0 != 0.0) && (path->f0 != 0.0))) {
    // Note: The following equivalences
    //    SNR0 = path->snrr
    //    SNRm = path->snr
    //    Dl = path->dl_sn
    //    Du = path->du_sn

    // Time spread
    d = path->distance;  // for readability
    if (d <= 2000.0) {
      tm = Min((2.5e7 * (1.0 - std::pow((path->frequency / path->bmuf), 2)) *
                std::pow(d, -2)),
               (7.0 - 0.00175 * d));
    } else {  // path->distance <= 2000.0
      tm = Min((4.27e-2 * (1.0 - std::pow((path->frequency / path->bmuf), 2)) *
                std::pow(d, 0.65)),
               3.5);
    }

    // Frequency spread
    fm = 0.02 * path->frequency * tm;

    // Time deciles
    dtu = 0.15 * tm;
    dtl = 0.15 * tm;

    // Frequency deciles
    dfu = 0.1 * fm;
    dfl = 0.1 * fm;

    // Probability that the required signal-to-noise ratio is achieved
    if (path->snr >= path->snrr) {
      path->rsn =
          Min(130.0 - 80.0 / (1.0 + ((path->snr - path->snrr) / path->dl_sn)),
              100.0);
    } else {  // (path->snr < path->snrr)
      path->rsn =
          Max((80.0 / (1.0 + ((path->snrr - path->snr) / path->du_sn)) - 30.0),
              0.0);
    }

    // Probability that the required time spread, T0, at a level of -10 dB
    // relative to the peak signal amplitude
    if (tm >= path->t0) {
      path->rt = Min((130.0 - 80.0 / (1.0 + (path->t0 - tm) / dtl)), 100.0);
    } else {  // (Tm < path->t0)
      path->rt = Max((80.0 / (1.0 + (tm - path->t0) / dtu) - 30.0), 0.0);
    }

    // Probability that the required frequency spread f0 at a level of -10 dB
    // relative to the peak signal amplitude
    if (fm >= path->f0) {
      path->rf = Min((130.0 - 80.0 / (1.0 + (path->f0 - fm) / dfl)), 100.0);
    } else {  // (Fm < path->f0)
      path->rf = Max((80.0 / (1.0 + (fm - path->f0) / dfu) - 30.0), 0.0);
    }
  }  // path->modulation == DIGITAL

  // End simplified approximate BCR calculation for digital modulation systems

  // Begin OCR Calculation

  if ((path->modulation == kDigital) && (path->distance <= 9000.0)) {
    // Table 3 P.842-4

    // There are three sums for this calculation that can be accomplished in one
    // loop:
    //    i) The interference sum with the protection ratio
    //    ii) The interference sum with the protection ratio and upper decile
    //    deviation iii) The interference sum with the protection ratio and
    //    lower decile deviation

    // First set all the deviations
    // Step 5: Set all the day-to-day deciles to 0 dB
    // Step 6: Upper decile deviation of the wanted signal, DuSh, was set to 5
    // dB above the lower decile deviations of the interfering signal is set to
    // 8 dB
    dlih = 8.0;

    // Step 9: Lower decile deviation of the wanted signal, DlSh, was set to 8
    // dB above the lower decile deviations of the interfering signal is set to
    // 8 dB
    duih = 5.0;

    // Prepare the sums that will be used in the following steps:
    //    Step 4: Median resultant signal-to-interference signal (dB)
    //    Step 7: Upper decile deviation of resultant signal-to-interference
    //    ratio (dB) Step 10: Lower decile deviation of resultant
    //    signal-to-interference ratio (dB)
    // Initialize the sums
    isum = 0.0;   // The interference sum with the protection ratio
    isumu = 0.0;  // The interference sum with the protection ratio and upper
                  // decile deviation
    isuml = 0.0;  // The interference sum with the protection ratio and lower
                  // decile deviation
    // ii[] came from the routine DigitalModulationSignalandInterferers() which
    // grouped all E and F2 layers together. Consequently the E and F2 layers
    // will have to be determined separately here. Note: In the F2 layer loop
    // the index is offset by 3 for the 3 E layer modes. E layer loop
    for (n = 0; n < kMaxMds; n++) {
      if (ii[n] != kNotIndex) {  //
        if (ii[n] < kMaxEmds) {  // E mode interference
          isum += std::pow(10.0, ((path->md_e[ii[n]].prw - path->a) / 10.0));
          isumu +=
              std::pow(10.0, ((path->md_e[ii[n]].prw - path->a + duih) / 10.0));
          isuml +=
              std::pow(10.0, ((path->md_e[ii[n]].prw - path->a - dlih) / 10.0));
        } else {  // F2 mode interference
          isum +=
              std::pow(10.0, ((path->md_f2[ii[n] - 3].prw - path->a) / 10.0));
          isumu += std::pow(
              10.0, ((path->md_f2[ii[n] - 3].prw - path->a + duih) / 10.0));
          isuml += std::pow(
              10.0, ((path->md_f2[ii[n] - 3].prw - path->a - dlih) / 10.0));
        }
      }
    }

    // In the situation where all the modes are signal and there is no
    // interference there is nothing more to do Return the values set by this
    // program with the interference set to
    if (isum == 0.0) {
      path->du_si = dush;
      path->dl_si = dlsh;
      path->mir = 0.0;
      path->ocr = path->bcr * path->mir / 100.0;
      return;
    }

    // Step 4: Determine the signal-to-interference ratio
    path->sir = s - 10.0 * std::log10(isum);

    // Step 7: Determine the upper decile deviation of the
    // signal-to-interference ratio
    path->du_si = std::sqrt(std::pow(dush, 2) +
                            std::pow(10.0 * std::log10(isum / isuml), 2));

    // Step 10: Determine the lower decile deviation of the
    // signal-to-interference ratio
    path->dl_si = std::sqrt(std::pow(dlsh, 2) +
                            std::pow(10.0 * std::log10(isumu / isum), 2));

    // Step 12: Circuit reliability in the presence of interference only for S/I
    // >= or < S/Ir
    if (path->sir >= path->sirr) {
      path->mir =
          Min(130.0 - 80.0 / (1.0 + ((path->sir - path->sirr) / path->dl_si)),
              100.0);
    } else {  // (SIR < path->sirr)
      path->mir =
          Max((80.0 / (1.0 + ((path->sirr - path->sir) / path->du_si))) - 30.0,
              0.0);
    }

    // Overall Circuit reliability in the absence of scattering
    path->ocr = path->bcr * path->mir / 100.0;

    // Find the Overall Circuit reliability with scattering
    EquatorialScattering(path, is);
  }

  // End OCR Calculation

  // SNR for the required reliability
  //
  // For details please see
  // "CCIR Report 322 Noise Variation Parameters"
  // Technical Document 2813, June 1995
  // D. C. Lawrence
  // Naval Command, Control and Ocean Surveillance Center
  // RDT&E Division
  // http://www.dtic.mil/dtic/tr/fulltext/u2/a298722.pdf
  //
  // Note: The NORM[40] = 1.28
  //     SNRXX = SNR50 +- t(XX%)*(D_u,l/1.28)

  if (path->snrxxp < 50) {
    path->snrxx = path->snr + path->du_sn * norm[50 - path->snrxxp] / norm[40];
  } else {  // path->Relr >= 50
    path->snrxx = path->snr - path->dl_sn * norm[path->snrxxp - 50] / norm[40];
  }

  return;

}  // End CircuitReliability()

// ModeSort() is used to return the index to the mode of interest.
//
//    INPUT
//      Mode *M[kMaxMds] - 3 E modes and 6 F2 modes in one array
//      int criteria - Flag that is either DOMINANT or SOONEST
//
//    OUTPUT
//      int order[kMaxMds] - Index array of the modes in the order desired
//
//    SUBROUTINES
//      None
static void ModeSort(Mode* modes[kMaxMds], int order[kMaxMds], int criteria) {
  int n, m;
  int j;

  // Initialize the order array
  m = 0;  // This is so the array gets loaded from 0
  for (n = 0; n < kMaxMds; n++) {
    // Find the modes that exist
    if (modes[n]->bmuf != 0.0) {
      order[m++] = n;
    }
  }

  if (criteria == kDominant) {
    for (n = 0; n < kMaxMds; n++) {
      if (order[n] != kNotIndex) {  // The mode exists
        for (m = 0; m < kMaxMds; m++) {
          if (order[m] != kNotIndex) {  // The mode exists
            if (modes[order[n]]->ew > modes[order[m]]->ew) {
              j = order[n];
              order[n] = order[m];
              order[m] = j;
            }
          }
        }
      }
    }
  } else if (criteria == kSoonest) {
    for (n = 0; n < kMaxMds; n++) {
      if (order[n] != kNotIndex) {  // The mode exists
        for (m = 0; m < kMaxMds; m++) {
          if (order[m] != kNotIndex) {  // The mode exists
            if ((modes[order[n]]->bmuf != 0.0) &&
                (modes[order[n]]->tau < modes[order[m]]->tau)) {
              j = order[n];
              order[n] = order[m];
              order[m] = j;
            }
          }
        }
      }
    }
  }

  return;

}  // End ModeSort()

// NumberofModes() - Counts the number of modes in the path structure
//
//    INPUT
//      PathData path
//
//    OUTPUT
//      returns the number of modes that exist
//
//    SUBROUTINES
//      None
static int NumberofModes(const PathData& path) {
  int n, count;

  count = 0;
  for (n = 0; n < kMaxEmds; n++) {
    // Only count the modes that exist
    if (path.md_e[n].bmuf != 0.0) {
      count += 1;
    }
  }
  for (n = 0; n < kMaxF2Mds; n++) {
    // Only cound the modes that exist
    if (path.md_f2[n].bmuf != 0.0) {
      count += 1;
    }
  }

  return count;

}  // End NumberofModes()

// DigitalModulationSignalandInterferers() Returns the signal that satisfies
// the amplitude ratio, A, and the time window, Tw. It also returns the
// indicies of the interfering modes in the array, ii[9] The latter is used
// in the calculation of overall circuit reliability, OCR
//
//   INPUT
//     PathData *path
//
//   OUTPUT
//     int is[kMaxMds] - Index array of the modes that meet the signal
//       criteria
//     int ii[kMaxMds] - Index array of the modes that meet the interference
//       criteria
//
//   SUBROUTINES
//     ElevationAngle()
//     NumberofModes()
//     ModeSort()
static double DigitalModulationSignalandInterferers(PathData* path,
                                                    int is[kMaxMds],
                                                    int ii[kMaxMds]) {
  int n, m, j;  // Temp

  double etw;  // Sum of the field strengths (dB) within path->a of the dominant
               // mode and Tw of the earlest arriving mode
  double ssum;     // Sum of the field strengths
  double s;        // Signal used in Step 1 Table 1 and Table 3 P.842-4
  double dh;       // Hop distance
  double hr;       // Reflection height
  double delta;    // Elevation angle
  double psi;      // Half hop angle
  double ptick;    // Slant range
  double deltat;   // Time window criteria
  double delta_a;  // A ratio criteria

  Mode* modes[kMaxMds];  // This array is so that all modes can be examined
                         // together independant of E or F2 layer
  // The following 2 arrays, iPrw and itau, are modes indicies arrays for the
  // digital BCR, SIR and OCR calculation
  int iew[9];
  int itau[9];

  // Initalize the order array
  for (n = 0; n < kMaxMds; n++) {
    iew[n] = kNotIndex;
    itau[n] = kNotIndex;
    ii[n] = kNotIndex;
    is[n] = kNotIndex;
  }

  // Although the slant range. ptick, was calculated in
  // MedianSkywaveFieldStrengthShort() is was calculated under the E layer
  // screening condition which is not relevant here so ptick must be calculated
  // here.
  if (path->distance <= 9000.0) {
    // Determine the time delay for all modes that exist
    // E layer modes
    // E layer reflection height
    hr = 110.0;
    for (n = path->n0_e; n < kMaxEmds; n++) {
      if (path->md_e[n].bmuf != 0.0) {  // Mode exists
        dh = path->distance / (n + 1);  // Hop distance
        delta = ElevationAngle(dh, hr);
        psi = dh / (2.0 * kEarthRadius);
        ptick = 2.0 * kEarthRadius * (std::sin(psi) / std::cos(delta - psi));
        path->md_e[n].tau = (n + 1) * (ptick / kSpeedOfLight) * 1000.0;
      }
    }

    // F2 layer modes
    // The reflection height for each F2 mode was calculated in
    // ELayerScreeningFrequency()
    for (n = path->n0_f2; n < kMaxF2Mds; n++) {
      if (path->md_f2[n].bmuf != 0.0) {  // Mode exists
        hr = path->md_f2[n].hr;
        dh = path->distance / (n + 1);  // Hop distance
        delta = ElevationAngle(dh, hr);
        psi = dh / (2.0 * kEarthRadius);
        ptick = 2.0 * kEarthRadius * (std::sin(psi) / std::cos(delta - psi));
        path->md_f2[n].tau = (n + 1) * (ptick / kSpeedOfLight) * 1000.0;
      }
    }

    // Do the following if there are 2 or more modes
    if (NumberofModes(*path) >= 2) {
      // For this calculation the layers don't matter so set up an array of all
      // the modes so that a single loop can be used Point the M[] array at all
      // of the modes in path
      for (n = 0; n < kMaxEmds; n++) {
        modes[n] = &path->md_e[n];
      }
      for (n = 0; n < kMaxF2Mds; n++) {
        modes[n + 3] = &path->md_f2[n];
      }

      // P.533-12 Section 10.2.3 Reliability prediction procedure
      // Step 1: Determination of the dominant mode, Ew
      ModeSort(modes, iew, kDominant);  // iEw[0] is the dominant mode

      // Order the modes by time also
      ModeSort(modes, itau, kSoonest);  // itau[0] is the earlest mode

      // Step 2: All other active modes with strengths exceeding (Ew - A (dB))
      // are identified. Step 3: The first arriving mode is identified, and all
      // modes within the time window, Tw, measured from the first arriving
      // mode, are identified. Step 4: For path lengths up to 7000 km, a power
      // summation of the modes arriving within the window is made, or for path
      // lengths between 7000 and 9000 km the interpolation procedure is used.
      // the basic circuit reliability, BCR, is determined using the same method
      // as in the analog modulation. Step 2 gives an amplitude criteria and
      // Step 3 gives a delay criteria and determine the modes which fulfill
      // both of these criteria. Step 4 details what to do with the modes that
      // meet the criteria.

      // The zeroth element in the itau[] array is the soonest arriving mode.
      deltat = (modes[itau[0]]->tau +
                path->tw / 1000.0);  // The tau for each mode is in seconds
                                     // where the time window, TW, is in mS
      // The zeroth element in the iEw[] array is the dominant mode.
      delta_a = (modes[iew[0]]->prw - path->a);

      // Initialize signal sum
      ssum = 0.0;
      for (n = 0; n < kMaxMds; n++) {
        // Sum the mode as signals that satisfy the following criteria:
        //    i) The mode exists
        //    ii) The mode within the A ratio of the dominant mode median
        //    received power iii) The mode arrives within TW of the earlest
        //    arriving mode
        if (modes[n]->bmuf != 0.0) {
          if ((modes[n]->prw >= delta_a) && (modes[n]->tau <= deltat)) {
            ssum += std::pow(std::pow(10.0, modes[n]->ew / 10.0), 2);
            is[n] = n;
          } else {  // If the mode is not determined to be a signal then it is
                    // interference.
            // Store the index of the interfering modes for later use in the
            // calculation of the signal-to-interference ratio (See Table 3
            // P.842-4).
            ii[n] = n;
          }
        }
      }

      // Only determine Etw if there is a mode that satisfies the criteria above
      // otherwise Etw is set to the something small
      if (ssum > 0) {
        etw = 10.0 * std::log10(std::sqrt(ssum));
      } else {
        etw = kTinyDb;
      }

      // Use the combined mode power, Ssum, and the antenna gain, Grw
      s = etw + path->grw - 20.0 * std::log10(path->frequency) - 107.2;

    } else {  // (NumberofModes(*path) < 2)
      // There is only one mode.
      s = path->pr;
    }
  }  // if(path->distance <= 9000.0)
  else {  // (path->distance > 9000.0)
    s = path->pr;
  }

  // The ii[] and is[] arrays need to be ordered.
  for (n = 0; n < kMaxMds; n++) {
    for (m = 0; m < kMaxMds; m++) {
      if (ii[n] < ii[m]) {
        j = ii[n];
        ii[n] = ii[m];
        ii[m] = j;
      }
      if (is[n] < is[m]) {
        j = is[n];
        is[n] = is[m];
        is[m] = j;
      }
    }
  }

  return s;
}

// EquatorialScattering() - Determines the equatorial scattering by the
//   method described in P.533-12 Section 10.3 "Equatorial Scattering"
//
//    INPUT
//      PathData *path
//      int is[kMaxMds] - Index array of the modes identified as interference
//
//    OUTPUT
//      path->ocrs - Overall circuit reliability with scattering
//
//    SUBROUTINES
//      FindFlambdad()
//      FindFTl()
static void EquatorialScattering(PathData* path, int is[kMaxMds]) {
  double pm;                  // Mode within the amplitude ratio and time window
  double pt_spread[kMaxMds];  // Time spread of the mode which satisfies the
                              // amplitude and time criteria
  double t_spread =
      1.0;              // Standard deviation of the time spread, taken as 1 mS
  double tau;           // Time delay being considered
  double taum;          // Time delay of the mode
  double pf_spread[2];  // Frequency spreading of the dominant mode
  double f_spread =
      3.0;    // Standard deviation of the frequency spread, taken as 3 Hz
  double f;   // Frequency being considered
  double fm;  // Transmitted center frequency
  double probocc[kMaxMds];  // Probability of the occurrence of scattering
  double biggest;           // Temp
  double fr;                // Temp
  double fs;                // Temp
  double flambdad;          // Temp
  double ftl;               // Temp

  int n;       // Temp
  int use_cp;  // Flag

  // P.533-12 Section 10.3 "Equatorial Scattering"
  // Step 7: Find the time spread for the modes that are within the amplitude
  // ratio, A, and time window, Tw. The index for these modes can be found in
  // the array is[9] which was determined by the routine
  // DigitalModulationSignalandInterferers().

  if ((path->distance <= 9000.0) && (is[0] != kNotIndex)) {
    tau = path->tw;

    for (n = 0; n < kMaxMds; n++) {
      // Initialize PTspread to something tiny, DBL_MIN
      pt_spread[n] = DBL_MIN;
      if (is[n] != kNotIndex) {
        if (is[n] < kMaxEmds) {
          // The mode is an E mode
          pm = path->md_e[is[n]].ew;
          taum = path->md_e[is[n]].tau;
        } else {
          // The mode is a F2 mode
          pm = path->md_f2[is[n]].ew;
          taum = path->md_f2[is[n]].tau;
        }

        pt_spread[n] = 0.056 * pm *
                       std::exp(-(std::pow((tau - taum), 2)) /
                                (2.0 * std::pow(t_spread, 2)));
      }
    }

    // Step 8: Determine the frequency spreading of the dominant mode
    // Find the dominant mode
    if (is[0] < kMaxEmds) {
      // The mode is an E mode
      pm = path->md_e[is[0]].ew;
    } else {
      // The mode is a F2 mode
      pm = path->md_f2[is[0]].ew;
    }

    // Center frequency
    fm = path->frequency * 1e6;  // (Hz)

    // Frequency window
    f = path->fw;  // (Hz)

    pf_spread[0] =
        0.056 * pm *
        std::exp(-(std::pow((+f - fm), 2)) / (2.0 * std::pow(f_spread, 2)));
    pf_spread[1] =
        0.056 * pm *
        std::exp(-(std::pow((-f - fm), 2)) / (2.0 * std::pow(f_spread, 2)));

    // Step 9: Determine the probability of scattering occuring
    use_cp = false;
    // Determine if the time spread component is within the amplitude ratio, A,
    // of the dominant mode power level
    for (n = 0; n < kMaxMds; n++) {
      if (pt_spread[n] != DBL_MIN) {
        // Note: At this point pm is the dominant mode
        if ((pm - pt_spread[n]) >= path->a) {
          use_cp = true;
        }
      }
    }
    // Determine is the frequency spread components are within the amplitude
    // ratio, A, of the dominant mode power level
    for (n = 0; n < 2; n++) {
      if ((pm - pf_spread[n]) >= path->a) {
        use_cp = true;
      }
    }

    // Determine the coefficients for the probocc calculation that are
    // independant of the control point
    fr = (0.1 + 0.008 * Max(path->ssn, 160));
    fs = 0.55 + 0.45 * std::sin(60.0 * kDegToRad * ((path->month + 1.0) - 1.5));

    if (use_cp) {                      // Use the control points
      for (n = 0; n < kMaxMds; n++) {  // Examine all modes

        // Initialize variables for each mode
        probocc[n] = 0.0;
        flambdad = 0.0;
        ftl = 0.0;

        if ((is[n] != kNotIndex) &&
            (is[n] >=
             kMaxEmds)) {  // Does the mode exist and is it an F2 layer mode?
          if (is[n] == path->n0_f2) {  // Lowest order F2 mode
            if (path->distance <= path->dmax) {
              flambdad = FindFlambdad(path->cp[kMp]);
              ftl = FindFTl(path->cp[kMp]);
            } else {
              if (pt_spread[kTd02] >= pt_spread[kRd02]) {
                flambdad = FindFlambdad(path->cp[kTd02]);
                ftl = FindFTl(path->cp[kTd02]);
              } else {
                flambdad = FindFlambdad(path->cp[kRd02]);
                ftl = FindFTl(path->cp[kRd02]);
              }
            }
          } else {  // Higher order F2 modes
            if (path->distance <= path->dmax) {
              // Find the largest time scattering by brute force
              if ((pt_spread[kT1k] >= pt_spread[kR1k]) &&
                  (pt_spread[kT1k] >= pt_spread[kMp])) {
                flambdad = FindFlambdad(path->cp[kT1k]);
                ftl = FindFTl(path->cp[kT1k]);
              } else if ((pt_spread[kR1k] >= pt_spread[kT1k]) &&
                         (pt_spread[kR1k] >= pt_spread[kMp])) {
                flambdad = FindFlambdad(path->cp[kR1k]);
                ftl = FindFTl(path->cp[kR1k]);
              } else if ((pt_spread[kMp] >= pt_spread[kR1k]) &&
                         (pt_spread[kMp] >= pt_spread[kT1k])) {
                flambdad = FindFlambdad(path->cp[kMp]);
                ftl = FindFTl(path->cp[kMp]);
              }
            } else {
              if ((pt_spread[kT1k] >= pt_spread[kR1k]) &&
                  (pt_spread[kT1k] >= pt_spread[kTd02]) &&
                  (pt_spread[kT1k] >= pt_spread[kMp]) &&
                  (pt_spread[kT1k] >= pt_spread[kRd02])) {
                flambdad = FindFlambdad(path->cp[kT1k]);
                ftl = FindFTl(path->cp[kT1k]);
              } else if ((pt_spread[kR1k] >= pt_spread[kT1k]) &&
                         (pt_spread[kR1k] >= pt_spread[kMp]) &&
                         (pt_spread[kR1k] >= pt_spread[kTd02]) &&
                         (pt_spread[kR1k] >= pt_spread[kRd02])) {
                flambdad = FindFlambdad(path->cp[kR1k]);
                ftl = FindFTl(path->cp[kR1k]);
              } else if ((pt_spread[kMp] >= pt_spread[kR1k]) &&
                         (pt_spread[kMp] >= pt_spread[kT1k]) &&
                         (pt_spread[kMp] >= pt_spread[kTd02]) &&
                         (pt_spread[kMp] >= pt_spread[kRd02])) {
                flambdad = FindFlambdad(path->cp[kMp]);
                ftl = FindFTl(path->cp[kMp]);
              } else if ((pt_spread[kTd02] >= pt_spread[kRd02]) &&
                         (pt_spread[kTd02] >= pt_spread[kMp]) &&
                         (pt_spread[kTd02] >= pt_spread[kT1k]) &&
                         (pt_spread[kTd02] >= pt_spread[kR1k])) {
                flambdad = FindFlambdad(path->cp[kTd02]);
                ftl = FindFTl(path->cp[kTd02]);
              } else if ((pt_spread[kRd02] >= pt_spread[kT1k]) &&
                         (pt_spread[kRd02] >= pt_spread[kMp]) &&
                         (pt_spread[kRd02] >= pt_spread[kR1k]) &&
                         (pt_spread[kRd02] >= pt_spread[kTd02])) {
                flambdad = FindFlambdad(path->cp[kRd02]);
                ftl = FindFTl(path->cp[kRd02]);
              }
            }
          }  // Higher order F2 modes
        }  // Does mode exist

        probocc[n] = flambdad * ftl * fr * fs;

      }  // for(n=0; n<9; n++)

      // Find the biggest probocc
      biggest = 0.0;
      for (n = 0; n < kMaxMds; n++) {
        if (probocc[n] > biggest) {
          biggest = probocc[n];
        }
      }

      path->probocc = biggest;

      // Find the overall circuit reliabilty with scattering
      path->ocrs = path->bcr * path->mir * (100.0 - path->probocc) / 10000.0;

    }  // useCP == TRUE
    else {  // useCP == FALSE

      path->ocrs = path->bcr * path->mir / 100.0;
    }
  }

  return;
}

// FindFlambdad() - Determines F sub lambda sub d in P.533-12 Appendix 1
//    to Annex 1 "A model for scattering of HF signals"
//
//  INPUT
//    Control point to determine F sub lambda sub d
//
//  OUTPUT
//    returns F sub lambda sub d
//
//  SUBROUTINES
//    None
static double FindFlambdad(const ControlPt& cp) {
  double lambdad;

  // Magnetic dip parameter
  lambdad = std::fabs(cp.dip[kHr100Km]);
  if ((0.0 <= lambdad) && (lambdad < 15.0 * kDegToRad)) {
    return 1.0;
  } else if ((15.0 * kDegToRad <= lambdad) && (lambdad < 25.0 * kDegToRad)) {
    return std::pow(((25.0 - lambdad) / 10.0), 2) * ((lambdad - 10.0) / 5.0);
  } else if ((25.0 * kDegToRad <= lambdad) && (lambdad <= 90.0 * kDegToRad)) {
    return 0.0;
  }

  return 0.0;
}

// FindTl() - Determines the F sub T sub l parameter in in P.533-12 Appendix
//   1 to Annex 1 "A model for scattering of HF signals"
//
//  INPUT
//    Control point of interest
//
//  OUTPUT
//    returns time parameter F sub T sub l for the calculation of Prob sub
//    occ
//
//  SUBROUTINES
//    None
static double FindFTl(const ControlPt& cp) {
  double tl;

  // Time parameter
  tl = LocalTime(cp);
  if ((0.0 < tl) && (tl <= 3.0)) {
    return 1.0;
  } else if ((3.0 < tl) && (tl <= 7.0)) {
    return std::pow(((7.0 - tl) / 4.0), 2) * ((tl - 1.0) / 2.0);
  } else if ((7.0 < tl) && (tl <= 19.0)) {
    return 0.0;
  } else if ((19.0 < tl) && (tl <= 20.0)) {
    return std::pow((tl - 19.0), 2) * (41.0 - 2.0 * tl);
  } else if ((20.0 < tl) && (tl <= 24.0)) {
    return 1.0;
  }

  return 0.0;
}
