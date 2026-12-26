#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

static void DominantMode(PathData* path);

// MedianAvailableReceiverPower() - Calculates the median available receiver
//   power by the method in ITU-R P.533-12 Section 6 "Median available
//   receiver power".
//
//    INPUT
//      PathData *path
//
//    OUTPUT
//      path->md_f2[].Prw - F2 mode received power
//      path->md_e[].Prw - E mode received power
//      path->pr - Median available received power
//      path->ep - The path field strength at the given path->distance.
//
//    SUBROUTINE
//      AntennaGain()
//      DominantMode()
//      AntennaGain08()
void MedianAvailableReceiverPower(PathData* path) {
  double sum_pr;  // Summation of individual mode powers
  double grw;  // Mode gain paths < 9000 km and the overall receiver gain paths
               // > 9000 km
  double prw;  // Greatest receive mode power

  int i;  // Temp

  double elevation;  // Antenna elevation

  // Intialize
  prw = kTinyDb;
  elevation = 2.0 * kPi;

  // In each case the receiver gain, Grw, must be determined. Grw is calculated
  // at the receiver elevation angles for paths less than 9000 km. While for
  // paths >= 9000 km the largest gain between 0 and 8 degrees is used.

  if (path->distance <= 7000.0) {
    // For each mode power to the total received power sum as given in Eqn (38)
    // P.533-12 This can be done as each mode power is calculated
    sum_pr = 0.0;

    // Calculate the available signal power Prw (dBW) for each mode from
    // sky-wave field strength Ew (dB(1 µV/m)), frequency f (MHz) and Grw
    // lossless receiving antenna of gain.

    // Do any E-layer modes exist if so proceed
    // See "Modes considered" Section 5.2.1 P.533-12

    if (path->n0_e != kNoLowestMode) {
      for (i = path->n0_e; i < kMaxEmds; i++) {
        if (((i == path->n0_e) &&
             (path->distance / (path->n0_e + 1) <= 2000.0)) ||
            ((i != path->n0_e) && (path->md_e[i].bmuf != 0.0))) {
          // Find the receiver gain for this mode.
          path->md_e[i].grw =
              AntennaGain(*path, path->a_rx, path->md_e[i].ele, kRxToTx);

          path->md_e[i].prw = path->md_e[i].ew + path->md_e[i].grw -
                              20.0 * std::log10(path->frequency) - 107.2;

          // Determine if this is the greatest received power
          // If this is first time in the loop i == path->n0_e then initialize
          // Prw
          if (prw < path->md_e[i].prw) {
            // Prw is the greatest power
            prw = path->md_e[i].prw;

            // Point to the dominant mode and set the dominant mode index.
            path->dm_ptr = &path->md_e[i];
            path->dm_idx = i;
          }

          // Add this mode to the sum.
          sum_pr += std::pow(10.0, path->md_e[i].prw / 10.0);
        }
      }
    }
    // F2 modes
    // Do any F2-layer modes exist if so proceed
    if (path->n0_f2 != kNoLowestMode) {
      for (i = path->n0_f2; i < kMaxF2Mds; i++) {
        if (((i == path->n0_f2) &&
             (path->distance / (path->n0_f2 + 1) <= path->dmax) &&
             (path->md_f2[i].fs < path->frequency)) ||
            ((i != path->n0_f2) && (path->md_f2[i].bmuf != 0.0) &&
             (path->md_f2[i].fs < path->frequency))) {
          // Find the receiver gain for this mode.
          path->md_f2[i].grw =
              AntennaGain(*path, path->a_rx, path->md_f2[i].ele, kRxToTx);

          path->md_f2[i].prw = path->md_f2[i].ew + path->md_f2[i].grw -
                               20.0 * std::log10(path->frequency) - 107.2;

          // Determine if this is the greatest received power.
          // If there was an E mode then Prw is already set to that power
          if (prw < path->md_f2[i].prw) {
            // Prw is the greatest power.
            prw = path->md_f2[i].prw;

            // Point to the dominant mode and set the dominant mode index.
            path->dm_ptr = &path->md_f2[i];
            path->dm_idx = i + 3;
          }

          // Add this mode to the sum.
          sum_pr += std::pow(10.0, path->md_f2[i].prw / 10.0);
        }
      }
    }

    // Now that the modes are calculated, set the path parameters.
    // Find the total received power.
    // If the SumPr is 0 then set the path->pr to something small
    if ((sum_pr != 0.0) && (path->dm_ptr != nullptr)) {
      path->pr = 10.0 * std::log10(sum_pr);
      // The dominant mode is known so set any values in the path structure that
      // are relevant.
      DominantMode(path);
    } else {
      // There are no E modes and all the F2 modes are screened
      path->pr = kTinyDb;
    }

    // Save the path field strength. For this distance select Es, which includes
    // E layer screening.
    path->ep = path->es;

  } else if ((7000.0 < path->distance) && (path->distance < 9000.0)) {
    // Determine the receiver gain.
    grw = AntennaGain08(*path, path->a_rx, kRxToTx, &elevation);

    // Use the interpolated power, Ei.
    path->pr = path->ei + grw - 20.0 * std::log10(path->frequency) - 107.2;

    // The path receiver gain Grw.
    path->grw = grw;

    // Save the path field strength, which at this distance is Ei.
    path->ep = path->ei;

    // Set the rx antenna elevation to the  long path rx elevation
    path->ele = elevation;

  } else {  // path->distance >= 9000.0)
    // Determine the receiver gain.
    grw = AntennaGain08(*path, path->a_rx, kRxToTx, &elevation);

    // Use the combined mode power, El, and the antenna gain between 0 and 8
    // degrees, Grw.
    path->pr = path->el + grw - 20.0 * std::log10(path->frequency) - 107.2;

    // The path receiver gain Grw.
    path->grw = grw;

    // Save the path field strength, which at this distance is El.
    path->ep = path->el;

    // Set the rx antenna elevation to the  long path rx elevation
    path->ele = elevation;
  }

  return;
}

// DominantMode() - Stores values that are associated with the dominant
//    to the path structure. These are strictly not part of the standard
//    P.533-12 but are provided for continuity in the analysis.
//
//    INPUT
//      PathData *path
//
//    OUTPUT
//      path->grw
//      path->ele
//
//    SUBROUTINES
//      None
static void DominantMode(PathData* path) {
  // Select the dominant mode to represent the median path behavior.
  // The path receiver gain is the dominant mode receiver gain.
  path->grw = path->dm_ptr->grw;

  // The path elevation angle is the dominant mode elevation angle.
  path->ele = path->dm_ptr->ele;
}
