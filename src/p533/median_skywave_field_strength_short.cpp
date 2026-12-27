#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// Testing
// This turns diagnostic prints off (FALSE) and on (TRUE)
constexpr bool kBarf = false;
constexpr bool kBarfNomodes = false;
constexpr int kTxEnd = 0;
constexpr int kRxEnd = 1;
// Testing

constexpr double kNoIl = 9.14;
constexpr bool kPen = true;  // Use penetration points for absorption
// #define PEN     FALSE // Use the absorption method in P.533-12

static double DiurnalAbsorptionExponent(const ControlPt& cp, int month);
static double AbsorptionFactor(const ControlPt& cp, int month);
static double AbsorptionLayerPenetrationFactor(double t);
static double AbsorptionTerm(const ControlPt& cp, int month, double fv);
static double FindLh(const ControlPt& cp, double dh, int hour, int month);
static double PenetrationPoints(PathData* path, double noh, double hr,
                                double fv);
static int WhatSeasonforLh(Location l, int month);
static int SmallestCPfoF2(const PathData& path);

// MedianSkywaveFieldStrengthShort() - Calculate the median skywave field
//   strength as described in ITU-R P.533-12 Section 5.2 paths up to 7000 km
//   There is an unavoidable amount of redundancy in this routine. The same
//   code statements are executed for the E and F2 layers. This means that
//   if alterations to the subroutine are necessary, the changes must be in
//   the E layer and F2 layer loop. The advantage to doing it this way is
//   that a jumbling of the E and F2 layers is avoided. All of the nine
//   modes could be treated together in an array. This would be more
//   efficient but less readable. This project goal was to write code that
//   follows the standard flow as closely as possible.
//
//   INPUT
//     PathData *path
//
//   OUTPUT
//     path->md_e[].Lb - E mode losses (dB)
//     path->md_e[].Ew - E mode field strength (dB(1uV/m))
//     path->md_f2[].Lb - F2 mode losses (dB)
//     path->md_f2[].Ew - F2 mode field strength (dB(1uV/m))
//     path->es - Median field strength with E layer screening
//     path->md_f2[n].ele - F2 mode elevation angle
//     path->md_e[n].ele - E mode elevation angle
//
//   SUBROUTINES
//     SmallestCPfoF2()
//     ElevationAngle()
//     IncidenceAngle()
//     AbsorptionTerm()
//     FindLh()
//     AntennaGain()
void MedianSkywaveFieldStrengthShort(PathData* path) {
  // Temp
  double dh;           // Hop length
  double delta;        // Elevation angle
  double psi;          // Hop half angle
  double hr_e, hr_f2;  // The mirror reflection points for the E and F2 layers
  double fv;           // Vertical-incidence wave frequency
  double pt;           // Tx power (dB(1 kW))
  double li;           // Absorption loss (dB) for the n-hop mode
  double gt;           // Tx antenna gain in the desired direction (dB)
  double aoi110;       // Angle of incidence at 110 km
  double at;   // Absorption term. There can be up to 5 absorption terms one for
               // each control point
  double fl;   // Mean electron gyrofrequency at 100 km at the control point
  double lm;   // "Above-the-MUF" loss
  double lg;   // Ground reflection loss
  double lh;   // Auroral and "Other" signal loss
  double etw;  // Median field strength
  double ssn;  // Sun spot number

  int n;
  int mpltime;  // Midpath local time
  // End Temp

  // Only do this subroutine if the path is less than or equal to 9000 km if not
  // exit
  if (path->distance > 9000) return;

  // 5.2 Paths up to 7000 km
  // 5.2.1 Modes considered
  //    The modes considered will be determined by if statements within the
  //    E and F2 layer calculation loops
  // 5.2.2 Field strength determination

  // For this calculation the SSN is restricted to 160
  ssn = Min(path->ssn, kMaxSsn);

  // This procedure applies only to paths less than 7000 km where it is the only
  // method used and paths greater than 7000 km but less than 9000 km where the
  // field strength is interpolated with the long path method

  // Initialize the mirror reflection height for the E-Layer
  hr_e = 110.0;

  // Determine the mirror reflection height for the F2 layers
  // Use hr_F2 in this routine for readability
  if (path->distance >
      path->dmax) {  // Note the path->distance is less than 9000 and
                     // path->distance is greater than dmax
    // Find the smallest foF2 amongst the control points
    hr_f2 =
        Min((1490.0 / path->cp[SmallestCPfoF2(*path)].m3kf2) - 176.0, 500.0);
  } else {  // (path->distance <= path->dmax)
    // Use the midpoint to determine the mirror reflection height
    hr_f2 = path->cp[kMp].hr;
  }

  //
  // Although the calculations for E and F2 layers are for the most part the
  // same in order to not obscure the calculation relative to the standard
  // each layer will be dealt within its own loop.
  //

  // Determine the local time at the midpath point
  mpltime = static_cast<int>(LocalTime(path->cp[kMp]));

  // Begin E modes median sky-wave field strength calculation
  // Does a low order E mode exist?
  if (path->n0_e != kNoLowestMode) {
    // Determine the E modes that satisfy the criteria.
    for (n = path->n0_e; n < kMaxEmds; n++) {
      if (((n == path->n0_e) &&
           (path->distance / (path->n0_e + 1.0) <=
            2000.0))  // The lowest order mode is less than 2000 km.
          || ((n > path->n0_e) &&
              (path->md_e[n].bmuf != 0.0))) {  // higher order modes

        // Find the elevation angle from equation 13 Section 5.1 Elevation angle
        // ITU-R P.533-12
        delta = ElevationAngle(path->distance / (n + 1.0), hr_e);

        // Store the elevation angle, but use delta elsewhere here for
        // readability.
        path->md_e[n].ele = delta;

        // angle of incidence at height hr = 110 km
        aoi110 = IncidenceAngle(delta, hr_e);

        // Vertical-incidence wave frequency
        fv = path->frequency * std::cos(aoi110);

        // Hop distance
        dh = path->distance / (n + 1.0);

        // Find the virtual slant range (19).
        psi = dh / (2.0 * kEarthRadius);

        path->ptick = std::fabs(2.0 * kEarthRadius *
                                ((std::sin(psi) / std::cos(delta + psi)))) *
                      (n + 1.0);

        // Determine the number of control points.
        if (path->distance <= 2000.0) {
          if (kPen) {
            at = PenetrationPoints(path, n, hr_e, fv);
          } else {
            // Find the loss due to all the absorption terms in Li
            // The absorption term includes loss from solar zenith angles,
            // ATnoon and phin(fv/foE)
            at = AbsorptionTerm(path->cp[kMp], path->month, fv);
          }

          // Determine the longitudinal gyrofrequency
          fl = std::fabs(path->cp[kMp].fh[kHr100Km] *
                         std::sin(path->cp[kMp].dip[kHr100Km]));

          // Determine auroral and other signal losses
          lh = FindLh(path->cp[kMp], dh, mpltime, path->month);
        } else {  // (path->distance > 2000.0) There are three control points

          if (kPen) {
            at = PenetrationPoints(path, n, hr_e, fv);
          } else {
            // Find the loss due to all the absorption terms in Li
            // The absorption term includes loss from solar zenith angles,
            // ATnoon and phin(fv/foE)
            at = (AbsorptionTerm(path->cp[kMp], path->month, fv) +
                  AbsorptionTerm(path->cp[kT1k], path->month, fv) +
                  AbsorptionTerm(path->cp[kR1k], path->month, fv)) /
                 3.0;
          }

          // Determine the average longitudinal gyrofrequency
          fl = (std::fabs(path->cp[kMp].fh[kHr100Km] *
                          std::sin(path->cp[kMp].dip[kHr100Km])) +
                std::fabs(path->cp[kT1k].fh[kHr100Km] *
                          std::sin(path->cp[kT1k].dip[kHr100Km])) +
                std::fabs(path->cp[kR1k].fh[kHr100Km] *
                          std::sin(path->cp[kR1k].dip[kHr100Km]))) /
               3.0;

          // Determine auroral and other signal losses
          lh = (FindLh(path->cp[kMp], dh, mpltime, path->month) +
                FindLh(path->cp[kT1k], dh, mpltime, path->month) +
                FindLh(path->cp[kR1k], dh, mpltime, path->month)) /
               3.0;
        }  // (path->distance <= 2000.0)

        // All the variable have been calculated to determine
        // Absorption loss (dB) for an n-hop mode, Li
        li = ((n + 1.0) * (1.0 + 0.0067 * ssn) * at) /
             (std::pow((path->frequency + fl), 2) * std::cos(aoi110));

        // "Above-the-MUF" loss
        if (path->frequency <= path->md_e[n].bmuf) {
          lm = 0.0;
        } else {  // (path->frequency > path->md_e[n].BMUF)
          lm = Min(
              46.0 * std::pow(((path->frequency / path->md_e[n].bmuf) - 1.0),
                              0.5) +
                  5,
              58.0);
        }

        // Ground reflection loss
        lg = 2.0 *
             ((n + 1.0) - 1.0);  // n is a C index starting at 0 instead of 1

        // "Not otherwise included" loss
        path->lz = kNoIl;

        // The ray path basic transmission loss for the mode under consideration
        path->md_e[n].lb = 32.45 + 20.0 * std::log10(path->frequency) +
                           20.0 * std::log10(path->ptick) + li + lm + lg + lh +
                           path->lz;

        // Tx antenna gain in the desired direction (dB)
        gt = AntennaGain(*path, path->a_tx, delta, kTxToRx);

        // Transmit power
        pt = path->txpower;

        path->md_e[n].ew = 136.6 + pt + gt +
                           20.0 * std::log10(path->frequency) -
                           path->md_e[n].lb;

        // Testing
        if (kBarf) {
          std::printf("\nMSFSS: **** Start %dE mode Field Strength ********\n",
                      (n + 1));
          std::printf("MSFSS: Average over CPs of Absorption Terms \t\t%f\n",
                      at);
          std::printf("MSFSS: Average over CPs of longitudinal fH (fL) \t%f\n",
                      fl);
          std::printf("MSFSS: Average over CPs Auroral etc loss (Lh) \t\t%f\n",
                      lh);
          std::printf("MSFSS: Absorption loss for %dE mode Li \t\t\t\t%f\n",
                      (n + 1), li);
          std::printf("MSFSS: Angle of Arrival at 110 km \t\t%f\n",
                      aoi110 * kRadToDeg);
          std::printf("MSFSS: Oblique Frequency (fv) \t\t\t%f\n", fv);
          std::printf("MSFSS: Above-the-MUF loss (Lm) \t\t\t%f\n", lm);
          std::printf("MSFSS: Ground-Reflection loss (Lg) \t\t%f\n", lg);
          std::printf("MSFSS: \"Otherwise included\" loss (Lz) \t%f\n",
                      path->lz);
          std::printf("MSFSS: Antenna Gain (Gt) \t\t%f\n", gt);
          std::printf("MSFSS: Transmitter power (Pt) \t%f\n", pt);
          std::printf("MSFSS: Hop distance (dh) \t\t%f\n", dh);
          std::printf("MSFSS: Elevation angle (delta) \t%f\n",
                      delta * kRadToDeg);
          std::printf("MSFSS: Hop angle (d/2R0) \t\t%f\n", psi * kRadToDeg);
          std::printf("MSFSS: Slant path (p') \t\t\t%f\n", path->ptick);
          std::printf("MSFSS: path->Md_E[%d].Lb \t\t%f\n", n, path->md_e[n].lb);
          std::printf("MSFSS: path->Md_E[%d].Ew \t\t%f\n", n, path->md_e[n].ew);
          std::printf("MSFSS: **** End %dE mode Field Strength **********\n\n",
                      (n + 1));
        }
        // Testing

      } else {
        break;  // There is no E modes that satisfiy the criteria
      }  // The lowest order E mode is less than 2000 km and higher modes.
    }
  }  // End E modes median sky-wave field strength calculation

  //

  // Begin F2 modes median sky-wave field strength calculation
  // Does a low order F2 mode exist?
  if (path->n0_f2 != kNoLowestMode) {
    // Determine the F2 mode that satisfy the criteria.
    for (n = path->n0_f2; n < kMaxF2Mds; n++) {
      // Modes Considered:
      // Any mode that has an E-layer maximum screening frequency that is less
      // than the operating frequency. The lowest order mode must also have hops
      // that are less than dmax km
      if (((n == path->n0_f2) &&
           (path->distance / (path->n0_f2 + 1.0) <= path->dmax) &&
           (path->md_f2[n].fs < path->frequency)) ||
          (((n > path->n0_f2) && (path->md_f2[n].bmuf != 0.0)) &&
           (path->md_f2[n].fs < path->frequency))) {  // higher order modes

        // Find the elevation angle from equation 13 Section 5.1 Elevation
        // angle. ITU-R P.533-12
        delta = ElevationAngle(path->distance / (n + 1.0), hr_f2);

        // Store the elevation angle
        path->md_f2[n].ele = delta;

        // angle of incidence at height hr = 110 km
        aoi110 = IncidenceAngle(delta, 110.0);

        // Vertical-incidence wave frequency
        fv = path->frequency * std::cos(aoi110);

        // Hop distance
        dh = path->distance / (n + 1.0);

        // Find the virtual slant range (19)
        psi = dh / (2.0 * kEarthRadius);

        // Calculate the slant range
        path->ptick = std::fabs(2.0 * kEarthRadius *
                                ((std::sin(psi) / std::cos(delta + psi)))) *
                      (n + 1.0);

        // Determine the number of control points
        if (path->distance <= 2000.0) {  // Use the mid-path control point

          if (kPen) {
            at = PenetrationPoints(path, n, hr_f2, fv);
          } else {
            // Find the loss due to all the absorption terms in Li
            // The absorption term includes loss from solar zenith angles,
            // ATnoon and phin(fv/foE)
            at = AbsorptionTerm(path->cp[kMp], path->month, fv);
          }

          // Determine the longitudinal gyrofrequency
          fl = std::fabs(path->cp[kMp].fh[kHr100Km] *
                         std::sin(path->cp[kMp].dip[kHr100Km]));

          // Determine auroral and other signal losses
          lh = FindLh(path->cp[kMp], dh, mpltime, path->month);
        } else if ((2000.0 < path->distance) &&
                   (path->distance <=
                    path->dmax)) {  // There are three control points

          if (kPen) {
            at = PenetrationPoints(path, n, hr_f2, fv);
          } else {
            // Find the loss due to all the absorption terms in Li
            // The absorption term includes loss from solar zenith angles,
            // ATnoon and phin(fv/foE)
            at = (AbsorptionTerm(path->cp[kMp], path->month, fv) +
                  AbsorptionTerm(path->cp[kT1k], path->month, fv) +
                  AbsorptionTerm(path->cp[kR1k], path->month, fv)) /
                 3.0;
          }

          // Determine the average longitudinal gyrofrequency
          fl = (std::fabs(path->cp[kMp].fh[kHr100Km] *
                          std::sin(path->cp[kMp].dip[kHr100Km])) +
                std::fabs(path->cp[kT1k].fh[kHr100Km] *
                          std::sin(path->cp[kT1k].dip[kHr100Km])) +
                std::fabs(path->cp[kR1k].fh[kHr100Km] *
                          std::sin(path->cp[kR1k].dip[kHr100Km]))) /
               3.0;

          // Determine auroral and other signal losses
          lh = (FindLh(path->cp[kMp], dh, mpltime, path->month) +
                FindLh(path->cp[kT1k], dh, mpltime, path->month) +
                FindLh(path->cp[kR1k], dh, mpltime, path->month)) /
               3.0;
        } else {  // There are 5 control points.

          if (kPen) {
            at = PenetrationPoints(path, n, hr_f2, fv);
          } else {
            // Find the loss due to all the absorption terms in Li.
            // The absorption term includes loss from solar zenith angles,
            // ATnoon and phin(fv/foE)
            at = (AbsorptionTerm(path->cp[kMp], path->month, fv) +
                  AbsorptionTerm(path->cp[kT1k], path->month, fv) +
                  AbsorptionTerm(path->cp[kR1k], path->month, fv) +
                  AbsorptionTerm(path->cp[kTd02], path->month, fv) +
                  AbsorptionTerm(path->cp[kRd02], path->month, fv)) /
                 5.0;
          }

          // Find the average longitudinal gyrofrequency
          fl = (std::fabs(path->cp[kMp].fh[kHr100Km] *
                          std::sin(path->cp[kMp].dip[kHr100Km])) +
                std::fabs(path->cp[kT1k].fh[kHr100Km] *
                          std::sin(path->cp[kT1k].dip[kHr100Km])) +
                std::fabs(path->cp[kR1k].fh[kHr100Km] *
                          std::sin(path->cp[kR1k].dip[kHr100Km])) +
                std::fabs(path->cp[kTd02].fh[kHr100Km] *
                          std::sin(path->cp[kTd02].dip[kHr100Km])) +
                std::fabs(path->cp[kRd02].fh[kHr100Km] *
                          std::sin(path->cp[kRd02].dip[kHr100Km]))) /
               5.0;

          // Determine auroral and other signal losses
          lh = (FindLh(path->cp[kMp], dh, mpltime, path->month) +
                FindLh(path->cp[kT1k], dh, mpltime, path->month) +
                FindLh(path->cp[kR1k], dh, mpltime, path->month) +
                FindLh(path->cp[kTd02], dh, mpltime, path->month) +
                FindLh(path->cp[kRd02], dh, mpltime, path->month)) /
               5.0;
        }  // (path->distance <= 2000.0)

        // All the variable have been calculated to determine
        // Absorption loss (dB) for an n-hop mode, Li.
        li = ((n + 1.0) * (1.0 + 0.0067 * ssn) * at) /
             (std::pow((path->frequency + fl), 2) * std::cos(aoi110));

        // "Above-the-MUF" loss
        if (path->frequency <= path->md_f2[n].bmuf) {
          lm = 0.0;
        } else {  // (path->frequency > path->md_f2[n].BMUF)
          if (path->distance <= 3000) {
            lm = Min(
                36.0 * std::pow(((path->frequency / path->md_f2[n].bmuf) - 1.0),
                                0.5) +
                    5.0,
                60.0);
          } else {
            lm = Min(70.0 * (path->frequency / path->md_f2[n].bmuf - 1.0) + 8,
                     80.0);
          }
        }

        // Ground reflection loss
        lg = 2.0 *
             ((n + 1.0) - 1.0);  // n is a C index starting at 0 instead of 1

        // "Not otherwise included" loss
        path->lz = kNoIl;

        // Calculate the total loss.
        path->md_f2[n].lb = 32.45 + 20.0 * std::log10(path->frequency) +
                            20.0 * std::log10(path->ptick) + li + lm + lg + lh +
                            path->lz;

        // Tx antenna gain in the desired direction (dB)
        gt = AntennaGain(*path, path->a_tx, delta, kTxToRx);

        pt = path->txpower;

        path->md_f2[n].ew = 136.6 + pt + gt +
                            20.0 * std::log10(path->frequency) -
                            path->md_f2[n].lb;

        // Testing
        if (kBarf) {
          std::printf("\nMSFSS: **** Start %dF2 mode Field Strength ********\n",
                      (n + 1));
          std::printf("MSFSS: Average over CPs of Absorption Terms \t\t%f\n",
                      at);
          std::printf("MSFSS: Average over CPs of longitudinal fH (fL) \t%f\n",
                      fl);
          std::printf("MSFSS: Average over CPs Auroral etc loss (Lh) \t\t%f\n",
                      lh);
          std::printf("MSFSS: Absorption loss for %dF2 mode Li \t\t\t\t%f\n",
                      (n + 1), li);
          std::printf("MSFSS: Angle of Arrival at 110 km \t\t%f\n",
                      aoi110 * kRadToDeg);
          std::printf("MSFSS: Oblique Frequency (fv) \t\t\t%f\n", fv);
          std::printf("MSFSS: Above-the-MUF loss (Lm) \t\t\t%f\n", lm);
          std::printf("MSFSS: Ground-Reflection loss (Lg) \t\t%f\n", lg);
          std::printf("MSFSS: \"Otherwise included\" loss (Lz) \t%f\n",
                      path->lz);
          std::printf("MSFSS: Antenna Gain (Gt) \t\t%f\n", gt);
          std::printf("MSFSS: Transmitter power (Pt) \t%f\n", pt);
          std::printf("MSFSS: Hop distance (dh) \t\t%f\n", dh);
          std::printf("MSFSS: Elevation angle (deg) (delta) \t%f\n",
                      delta * kRadToDeg);
          std::printf("MSFSS: hop angle (deg) (d/2R0) \t\t%f\n",
                      psi * kRadToDeg);
          std::printf("MSFSS: slant path (p') \t\t\t%f\n", path->ptick);
          std::printf("MSFSS: path->Md_F2[%d].Lb \t\t%f\n", n,
                      path->md_f2[n].lb);
          std::printf("MSFSS: path->Md_F2[%d].Ew \t\t%f\n", n,
                      path->md_f2[n].ew);
          std::printf("MSFSS: **** End %dF2 mode Field Strength **********\n\n",
                      (n + 1));
        }
        // Testing
      }
    }
  }  // End F2 modes median sky-wave field strength calculation

  // Determine the overall resultant equivalent median sky-wave field strength,
  // Es See "Modes considered" Section 5.2.1 P.533-12 Es should be very small,
  // reinitialize it for clarity.
  path->es = kTinyDb;
  // Initialize the other locals needed here.
  etw = 0.0;

  // Do any E-layer modes exist if so proceed
  if (path->n0_e != kNoLowestMode) {
    // Sum the lowest-order E-layer mode with hop length up to 2000 km
    // and the next two higher-order E-layer modes that exist;
    for (n = path->n0_e; n < kMaxEmds; n++) {
      if (((n == path->n0_e) &&
           (path->distance / (path->n0_e + 1) <= 2000.0)) ||
          ((n != path->n0_e) && (path->md_e[n].bmuf != 0.0))) {
        etw += std::pow(10.0, (path->md_e[n].ew / 10.0));
        path->md_e[n].mc = true;
      }
    }
  }

  // Do any F2-layer modes exist if so proceed
  if (path->n0_f2 != kNoLowestMode) {
    // Mode Considered: The lowest-order F2-layer mode with a hop length up to
    // dmax (km) and maximally the next five F2-layer higher-order modes. If
    // that mode's E layer screening frequency is less than the operating
    // frequency
    for (n = path->n0_f2; n < kMaxF2Mds; n++) {
      if (((n == path->n0_f2) &&
           (path->distance / (path->n0_f2 + 1) <= path->dmax) &&
           (path->md_f2[n].fs < path->frequency)) ||
          ((n != path->n0_f2) && (path->md_f2[n].bmuf != 0.0) &&
           (path->md_f2[n].fs < path->frequency))) {
        etw += std::pow(10.0, (path->md_f2[n].ew / 10.0));
        path->md_f2[n].mc = true;
      }
      // Testing
      else if (path->md_f2[n].fs < path->frequency) {
        if (kBarfNomodes) {
          std::printf(
              "\nMSFSS: *** %dF2 modes are screened by the E layer ********\n",
              n);
          std::printf("MSFSS: Path ID: %s\n", path->name);
          std::printf("MSFSS: %s to %s\n", path->txname, path->rxname);
          std::printf("MSFSS: Hour %d Month %d \n", path->hour, path->month);
          for (n = 1; n < kMaxF2Mds; n++)
            std::printf("MSFSS: %dF2 mode E layer screening freq: %7.3f\n",
                        n + 1, path->md_f2[n].fs);
          std::printf(
              "MSFSS: **** %dF2 modes are screened by the E layer ********\n",
              n);
        }
      }
      // Testing
    }
  }

  if (kBarfNomodes) {
    std::printf(
        "\nMSFSS: **** No E modes and all foF2 modes are screened by the E "
        "layer ********\n");
    std::printf("MSFSS: Path ID: %s\n", path->name);
    std::printf("MSFSS: %s to %s\n", path->txname, path->rxname);
    std::printf("MSFSS: Hour %d Month %d \n", path->hour, path->month);
    for (n = 1; n < kMaxF2Mds; n++)
      std::printf("MSFSS: %dF2 mode E layer screening freq: %7.3f\n", n + 1,
                  path->md_f2[n].fs);
    std::printf(
        "MSFSS: **** No E modes and all foF2 modes are screened by the E layer "
        "********\n");
  }

  // Find the field strength if there are any modes to consider
  // If there are no modes than path->es will remain equal to kTinyDb
  if (etw != 0.0) {
    path->es = 10.0 * std::log10(etw);  // Field strength with E layer screening
  } else {                              // All the modes have been screened
    // Testing
    if (kBarfNomodes) {
      std::printf(
          "\nMSFSS: **** No E modes and all foF2 modes are screened by the E "
          "layer ********\n");
      std::printf("MSFSS: Path ID: %s\n", path->name);
      std::printf("MSFSS: %s to %s\n", path->txname, path->rxname);
      std::printf("MSFSS: Hour %d Month %d \n", path->hour, path->month);
      for (n = 1; n < kMaxF2Mds; n++)
        std::printf("MSFSS: %dF2 mode E layer screening freq: %7.3f\n", n + 1,
                    path->md_f2[n].fs);
      std::printf(
          "MSFSS: **** No E modes and all foF2 modes are screened by the E "
          "layer ********\n");
    }
    // Testing
  }

  return;

}  // End Median Sky-wave Field Strength

// AbsorptionTerm() - Determines the absorption term from the three factors:
//   i) Absorption factor at local noon
//   ii) Absorption layer penetration factor
//   iii) Diurnal absorption exponent
//   These three factors can be seen in Figures 1, 2, and 3 of P.533-12
//   Section 5.2.2 "Field strength determination". The absorption factor is
//   the product of these three factors
//
//   INPUT
//     ControlPt CP - the Control point of interest
//     int month - The month index
//     double fv - Vertical-incidence wave frequency
//
//   OUTPUT
//     returns the absorption term used to calculate Li in Eqn (20)
//
//   SUBROUTINES
//     ZeroCP()
//     DiurnalAbsorptionExponent()
//     CalculateSolarParameters()
//     AbsorptionFactor()
//     AbsorptionLayerPenetrationFactor()
static double AbsorptionTerm(const ControlPt& cp, int month, double fv) {
  double p;           // Diurnal absorption exponent
  double chij;        // Solar zenith angle at the j-th control point
  double chijnoon;    // Solar zenith angle at the j-th control point at noon
  double fchij;       // Eqn (21) with chij argument
  double fchij_noon;  // Eqn (21) with chijnoon argument
  double at_noon;     // Absorption factor at local noon and R12 = 0
  double phin;        // Absorption layer penetration factor

  ControlPt cp_0;  // Temp control point

  // Zero the local control point
  ZeroCP(&cp_0);

  // Find the diurnal absorption exponent, p.
  p = DiurnalAbsorptionExponent(cp, month);

  // The solar zenith angle for the control point
  // Make sure that it doesn't exceed 102 degrees
  chij = Min(cp.sun.sza, 102.0 * kDegToRad);

  fchij = Max(std::pow(std::cos(0.881 * chij), p), 0.02);

  // Determine when noon is local time, then find the solar zenith angle.
  // To make this calculation, a temporary control point must be used
  // where the only variable necessary to initialize is the longitude.
  cp_0 = cp;
  // The hour that gets passed to CalculateSolarParameters() is a UTC fractional
  // hour The local noon in UTC has already been calculated and stored by
  // execution CalculateCPParameters() The month is in the path structure thus:
  // The hour for this calculation is cp[].Sun.lsn and
  // the month for this calculation is path->month.
  CalculateSolarParameters(&cp_0, month, cp.sun.lsn);

  // The solar zenith angle for the control point at noon local time.
  chijnoon = cp_0.sun.sza;

  fchij_noon = Max(std::pow(std::cos(0.881 * chijnoon), p), 0.02);

  // Find the remaining absorption parameters.
  at_noon = AbsorptionFactor(cp, month);

  phin = AbsorptionLayerPenetrationFactor(fv / cp.foe);

  // Testing
  if (kBarf) {
    std::printf("\nMSFSS: Control Point CP.L.lat %f CP.L.lng %f\n", cp.l.lat,
                cp.l.lng);
    std::printf("MSFSS: Absorption term (ATnoon*phin*Fchij/Fchijnoon) %f\n",
                at_noon * phin * fchij / fchij_noon);
    std::printf("MSFSS: ATnoon %f\n", at_noon);
    std::printf("MSFSS: phin %f\n", phin);
    std::printf("MSFSS: Fchij %f\n", fchij);
    std::printf("MSFSS: Fchijnoon %f\n", fchij_noon);
  }
  // Testing

  return at_noon * phin * fchij / fchij_noon;
}

// DiurnalAbsorptionExponent() Determine the diurnal absorption exponent, p.
//   The exponent, p, is a function of the month and magnetic dip angle.
//   The p vs magnetic dip angle graph is shown as Figure 3 ITU-R P.533-12.
//
//   INPUT
//     ControlPt CP - control point of interest
//     int month - month index
//
//   OUTPUT
//     return p the diurnal absorption exponent
//
//   SUBROUTINES
//     None
//
// This is based on CONTP() in REC533
//
// For latitude = 3.4464, magnetic dip = 2.89 and month = 4 the diurnal
// absorption exponent will be p = 0.689
static double DiurnalAbsorptionExponent(const ControlPt& cp, int month) {
  double ppt[12] = {30.0, 30.0, 30.0, 27.5, 32.5, 35.0,
                    37.5, 35.0, 32.5, 30.0, 30.0, 30.0};

  double pval1[6][2][7] = {
      {{1.510, -0.353, -0.090, 0.191, 0.133, -0.067, -0.053},
       {1.400, -0.365, -1.212, -0.049, 1.187, 0.119, -0.400}},
      {{1.490, -0.348, -0.055, 0.164, 0.160, -0.041, -0.080},
       {1.450, -0.119, -0.913, -0.640, 0.347, 0.458, 0.107}},
      {{1.520, -0.410, -0.138, 0.308, 0.267, -0.113, -0.133},
       {1.500, -0.492, -0.958, 0.216, 0.267, -0.029, 0.187}},
      {{1.580, -0.129, -0.228, -0.192, 0.200, 0.116, -0.027},
       {1.530, -0.468, -1.312, 0.096, 0.973, 0.057, -0.187}},
      {{1.590, 0.002, -0.102, -0.579, -0.467, 0.522, 0.613},
       {1.490, -0.937, -1.622, 1.365, 1.720, -0.873, -0.453}},
      {{1.600, -0.060, -0.175, -0.037, 0.147, -0.008, -0.027},
       {1.460, -0.881, -1.595, 0.901, 2.133, -0.395, -0.933}}};

  double pval2[6][2][7] = {
      {{1.60, -0.030, -0.135, -0.137, 0.053, 0.072, 0.027},
       {1.43, -0.902, -1.667, 0.905, 2.480, -0.383, -1.173}},
      {{1.59, -0.032, -0.083, -0.119, 0.000, 0.031, 0.053},
       {1.46, -0.831, -1.653, 0.708, 2.320, -0.257, -1.067}},
      {{1.59, -0.060, -0.180, -0.181, 0.267, 0.081, -0.107},
       {1.51, -0.809, -1.740, 0.750, 2.240, -0.301, -0.960}},
      {{1.57, -0.189, -0.207, -0.005, 0.293, 0.004, -0.107},
       {1.52, -0.433, -1.015, -0.017, 0.440, 0.115, 0.080}},
      {{1.55, -0.292, -0.275, 0.093, 0.427, -0.026, -0.187},
       {1.44, -0.279, -0.770, -0.266, 0.053, 0.245, 0.267}},
      {{1.51, -0.347, -0.082, 0.160, 0.093, -0.048, -0.027},
       {1.40, -0.355, -1.212, -0.102, 1.187, 0.172, -0.400}}};

  double p;       // ?
  double pp;      // ?
  double sx;      // ?
  double a;       // ?
  double moddip;  // Modified magnetic dip (or latitude) (degrees)

  int i, j;  // Loop indices

  // Initialize the exponent p
  p = 0.0;

  // Initialize the modified magnetic dip angle (degrees)
  moddip =
      std::fabs(std::atan2(cp.dip[kHr100Km], std::sqrt(std::cos(cp.l.lat))));

  if (moddip > 70.0 * kDegToRad) {
    moddip = 70.0 * kDegToRad;
  }

  if (cp.l.lat < 0.0) {
    month = month + 6;
    if (month > 11) month = month - 12;
  }

  pp = ppt[month] * kDegToRad;

  if (moddip > pp) {
    i = 1;
    moddip = -1.0 + 2.0 * (moddip - pp) / (70.0 * kDegToRad - pp);
  } else {
    i = 0;
    moddip = -1.0 + 2.0 * moddip / pp;
  }

  sx = 1.0;

  for (j = 0; j < 7; j++) {
    if (month <= 5) {
      a = pval1[month][i][j];
    } else {
      a = pval2[month - 6][i][j];
    }

    p = p + a * sx;
    sx = sx * moddip;
  }

  // Testing
  if (kBarf) {
    std::printf("\nMSFSS: p %f CP.L.lat %f CP.L.lng %f \n", p, cp.l.lat,
                cp.l.lng);
  }
  // Testing

  return p;
}

// AbsorptionFactor() Calculates the absorption factor ATnoon as shown
// Figure 1 ITU-R P.533-12
//
//    INPUT
//      ControlPt CP - Control point of interest
//      int month - month index
//
//    OUTPUT
//      returns ATnoon - The absorption factor at local noon and R12 = 0.
//
//    SUBROUTINES
//      None
//
// This routine is based on CONTAT() in REC533.
static double AbsorptionFactor(const ControlPt& cp, int month) {
  double x;        // ?
  double at_noon;  // Absorption factor at local noon and R12 = 0

  int i;  // Month index
  int j;  // Index

  double atno[9][29] = {
      {
          323.9, 297.5, 274.5, 256.4, 244.2, 235.0, 229.5, 226.1, 226.8,  // Win
          229.0, 232.5, 237.0, 243.4, 249.9, 258.1, 267.5, 277.5, 283.3,
          283.2,  // Win
          273.1, 257.0, 232.1, 201.4, 171.5, 146.0, 123.0, 103.1, 83.0,
          66.6  // Win
      },
      {
          312.1, 285.1, 263.1, 251.8, 249.5, 250.9, 254.5, 260.3, 266.7,
          272.3,  // Feb
          277.8, 280.3, 283.9, 284.5, 284.4, 283.0, 278.6, 273.0, 265.7,
          256.3,                                                         // Feb
          244.8, 232.0, 218.1, 204.5, 189.9, 172.3, 155.3, 135.5, 116.2  // Feb
      },
      {
          347.7, 321.9, 302.5, 293.8, 291.4, 289.3, 292.1, 296.6, 304.3,
          313.0,  // Mar
          321.7, 333.8, 342.6, 349.6, 355.2, 355.6, 352.2, 341.7, 327.3,
          308.4,                                                         // Mar
          286.0, 265.0, 244.1, 223.8, 202.8, 181.8, 160.8, 141.6, 123.4  // Mar
      },
      {
          338.0, 313.2, 297.0, 290.2, 292.1, 299.4, 308.0, 320.4, 331.6,
          340.7,  // Apr
          347.8, 353.8, 357.0, 360.0, 359.8, 358.3, 355.8, 350.8, 344.5,
          332.7,                                                         // Apr
          316.4, 292.5, 266.1, 236.4, 214.0, 193.8, 177.5, 165.0, 155.9  // Apr
      },
      {
          328.1, 303.8, 287.7, 282.5, 284.4,
          289.4, 294.8, 303.6, 312.9, 322.7,  // Su_Eq
          332.3, 343.8, 350.6, 358.7, 364.3,
          365.8, 362.4, 356.0, 346.7, 333.0,  // Su_Eq
          318.8, 299.7, 282.1, 260.5, 240.5,
          220.6, 203.9, 186.3, 173.0  // Su_Eq
      },
      {
          305.1, 288.5, 275.2, 273.7, 278.6, 288.9, 302.5, 319.3, 333.6,
          346.3,  // Summ
          356.3, 364.7, 371.7, 373.6, 374.2, 373.1, 370.5, 365.1, 358.5,
          347.7,                                                         // Summ
          335.0, 320.3, 299.1, 276.6, 253.2, 230.7, 214.0, 196.6, 185.3  // Summ
      },
      {
          345.4, 319.4, 298.7, 290.1, 290.0, 291.8, 296.3, 302.9, 312.1,
          320.1,  // Sep
          327.8, 334.1, 340.2, 343.3, 345.7, 346.5, 345.3, 341.1, 334.5,
          321.7,                                                         // Sep
          304.2, 286.8, 265.9, 244.8, 224.1, 204.5, 183.6, 164.1, 145.2  // Sep
      },
      {
          341.9, 314.8, 295.3, 277.9, 265.0, 258.2, 254.4, 255.8, 257.3,
          262.9,  // Oct
          268.5, 279.0, 287.5, 295.2, 299.6, 300.2, 298.9, 291.5, 279.0,
          262.6,                                                         // Oct
          245.7, 227.0, 203.6, 182.3, 163.2, 147.1, 133.9, 119.9, 110.8  // Oct
      },
      {
          318.8, 293.3, 268.3, 251.7, 240.4, 233.1, 229.4, 228.8, 230.5,
          235.5,  // Nov
          239.7, 242.6, 245.4, 247.5, 248.9, 249.9, 248.5, 244.4, 237.3,
          225.6,                                                        // Nov
          213.5, 195.2, 172.7, 151.3, 131.1, 113.1, 100.1, 89.0,  80.0  // Nov
      }};

  // Note: the month index into the array is as follows:
  //     Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec
  //   i =  0   1   2   3   4   5   5   4   6   7   8   0
  i = month;

  switch (i) {
    case kJul:
      i = 5;
      break;
    case kAug:
      i = 4;
      break;
    case kSep:
      i = 6;
      break;
    case kOct:
      i = 7;
      break;
    case kNov:
      i = 8;
      break;
    case kDec:
      i = 0;
      break;
  }

  x = std::fabs(cp.l.lat * kRadToDeg);
  if (x >= 70.0)
    x = 69.99;  // This is for the (int) casting of X so that j is not >= 28.
  x = x / 2.5;
  j = static_cast<int>(x);
  x = x - j;
  at_noon = atno[i][j + 1] * x + atno[i][j] * (1.0 - x);

  return at_noon;
}

// AbsorptionLayerPenetrationFactor() - Determines the absorption layer
//   penetration factor shown in Figure 2 P.533-12.
//
//   INPUT
//     T - the ratio of the Vertical-incidence wave frequency and foE
//
//   OUTPUT
//     returns phi the absorption layer penetration factor
//
//   SUBROUTINES
//     None
//
// This routine is based on PHIFUN() in REC533.
static double AbsorptionLayerPenetrationFactor(double t) {
  double x;
  double phi;

  if (t <= 1.0) {
    if (t < 0.0) {
      phi = 0.0;
    } else {
      x = (t - 0.475) / 0.475;
      phi = (((((-0.093 * x + 0.04) * x + 0.127) * x - .027) * x + 0.044) * x +
             0.159) *
                x +
            0.225;
      phi = Min(phi, 0.53);
    }
  } else {
    if (t <= 2.2) {
      x = (t - 1.65) / 0.55;
      phi =
          (((((.043 * x - .07) * x - .027) * x + .034) * x + .054) * x - .049) *
              x +
          .375;
      phi = Min(phi, 0.53);
    } else {
      if (t <= 10.0) {
        x = t;
        phi = 0.34 + (((10.0 - x) * 0.02) / 7.8);
      } else {
        phi = 0.34;
      }
    }
  }

  // Multiply by the scaling factor.
  phi = phi / 0.34;

  return phi;
}

// FindLh() - Finds the value of Lh from Table 2 ITU-R P.533-12 "Values of
//   Lh giving auroral and other signal losses".
//
//   INPUT
//     ControlPt CP
//     double dh - hop distance
//     int hour - hour index
//     int month - month index
//
//   OUTPUT
//     returns the value of Lh
static double FindLh(const ControlPt& cp, double dh, int hour, int month) {
  // The upper three blocks of the array
  // Lh[Transmission range][Season][Mid-path local time][Geomagnetic Latitude]
  // is for transmission ranges less than or equal to 2500 km.
  // The lower three blocks are for transmission ranges greater than 2500 km
  // Each block of [8][8] is for one of three seasons: Winter, Equinox and
  // Summer in each block eight columns are for the mid-path local time, t, in
  // 3-hour increments
  //        Eight rows are for the geomagnetic latitude, Gn

  // a) Transmission ranges less than or equal to 2500 km

  double lh[2][3][8][8] = {{{// Winter
                             {2.0, 6.6, 6.2, 1.5, 0.5, 1.4, 1.5, 1.0},
                             {3.4, 8.3, 8.6, 0.9, 0.5, 2.5, 3.0, 3.0},
                             {6.2, 15.6, 12.8, 2.3, 1.5, 4.6, 7.0, 5.0},
                             {7.0, 16.0, 14.0, 3.6, 2.0, 6.8, 9.8, 6.6},
                             {2.0, 4.5, 6.6, 1.4, 0.8, 2.7, 3.0, 2.0},
                             {1.3, 1.0, 3.2, 0.3, 0.4, 1.8, 2.3, 0.9},
                             {0.9, 0.6, 2.2, 0.2, 0.2, 1.2, 1.5, 0.6},
                             {0.4, 0.3, 1.1, 0.1, 0.1, 0.6, 0.7, 0.3}},
                            {// Equinox
                             {1.4, 2.5, 7.4, 3.8, 1.0, 2.4, 2.4, 3.3},
                             {3.3, 11.0, 11.6, 5.1, 2.6, 4.0, 6.0, 7.0},
                             {6.5, 12.0, 21.4, 8.5, 4.8, 6.0, 10.0, 13.7},
                             {6.7, 11.2, 17.0, 9.0, 7.2, 9.0, 10.9, 15.0},
                             {2.4, 4.4, 7.5, 5.0, 2.6, 4.8, 5.5, 6.1},
                             {1.7, 2.0, 5.0, 3.0, 2.2, 4.0, 3.0, 4.0},
                             {1.1, 1.3, 3.3, 2.0, 1.4, 2.6, 2.0, 2.6},
                             {0.5, 0.6, 1.6, 1.0, 0.7, 1.3, 1.0, 1.3}},
                            {// Summer
                             {2.2, 2.7, 1.2, 2.3, 2.2, 3.8, 4.2, 3.8},
                             {2.4, 3.0, 2.8, 3.0, 2.7, 4.2, 4.8, 4.5},
                             {4.9, 4.2, 6.2, 4.5, 3.8, 5.4, 7.7, 7.2},
                             {6.5, 4.8, 9.0, 6.0, 4.8, 9.1, 9.5, 8.9},
                             {3.2, 2.7, 4.0, 3.0, 3.0, 6.5, 6.7, 5.0},
                             {2.5, 1.8, 2.4, 2.3, 2.6, 5.0, 4.6, 4.0},
                             {1.6, 1.2, 1.6, 1.5, 1.7, 3.3, 3.1, 2.6},
                             {0.8, 0.6, 0.8, 0.7, 0.8, 1.6, 1.5, 1.3}}},
                           {{// b) Transmission ranges greater than 2500 km
                             // Winter
                             {1.5, 2.7, 2.5, 0.8, 0.0, 0.9, 0.8, 1.6},
                             {2.5, 4.5, 4.3, 0.8, 0.3, 1.6, 2.0, 4.8},
                             {5.5, 5.0, 7.0, 1.9, 0.5, 3.0, 4.5, 9.6},
                             {5.3, 7.0, 5.9, 2.0, 0.7, 4.0, 4.5, 10.0},
                             {1.6, 2.4, 2.7, 0.6, 0.4, 1.7, 1.8, 3.5},
                             {0.9, 1.0, 1.3, 0.1, 0.1, 1.0, 1.5, 1.4},
                             {0.6, 0.6, 0.8, 0.1, 0.1, 0.6, 1.0, 0.5},
                             {0.3, 0.3, 0.4, 0.0, 0.0, 0.3, 0.5, 0.4}},
                            {// Equinox
                             {1.0, 1.2, 2.7, 3.0, 0.6, 2.0, 2.3, 1.6},
                             {1.8, 2.9, 4.1, 5.7, 1.5, 3.2, 5.6, 3.6},
                             {3.7, 5.6, 7.7, 8.1, 3.5, 5.0, 9.5, 7.3},
                             {3.9, 5.2, 7.6, 9.0, 5.0, 7.5, 10.0, 7.9},
                             {1.4, 2.0, 3.2, 3.8, 1.8, 4.0, 5.4, 3.4},
                             {0.9, 0.9, 1.8, 2.0, 1.3, 3.1, 2.7, 2.0},
                             {0.6, 0.6, 1.2, 1.3, 0.8, 2.0, 1.8, 1.3},
                             {0.3, 0.3, 0.6, 0.6, 0.4, 1.0, 0.9, 0.6}},
                            {// Summer
                             {1.9, 3.8, 2.2, 1.1, 2.1, 1.2, 2.3, 2.4},
                             {1.9, 4.6, 2.9, 1.3, 2.2, 1.3, 2.8, 2.7},
                             {4.4, 6.3, 5.9, 1.9, 3.3, 1.7, 4.4, 4.5},
                             {5.5, 8.5, 7.6, 2.6, 4.2, 3.2, 5.5, 5.7},
                             {2.8, 3.8, 3.7, 1.4, 2.7, 1.6, 4.5, 3.2},
                             {2.2, 2.4, 2.2, 1.0, 2.2, 1.2, 4.4, 2.5},
                             {1.4, 1.6, 1.4, 0.6, 1.4, 0.8, 2.9, 1.6},
                             {0.7, 0.8, 0.7, 0.3, 0.7, 0.4, 1.4, 0.8}}}};

  int season;   // season index
  int txrange;  // transmitter range index

  // Initialise to prevent warning C4701: potentially uninitialized local
  // variable 'mplt' used
  int mplt = 0;  // mid-path local time index

  // Initialise to prevent warning C4701: potentially uninitialized local
  // variable 'mplt' used
  int gmlat = 0;  // geomagnetic latitude index

  Location gn;

  // Initialize the geomagnetic coordinates.
  gn.lat = 0.0;
  gn.lng = 0.0;

  // Find the geomagnetic coordinates for location of the control point.
  GeomagneticCoords(cp.l, &gn);

  // Determine the season index for the Lh array.
  season = WhatSeasonforLh(cp.l, month);

  // Lh[Transmission range][season][geomagnetic latitude][mid-path local time]
  // Determine the indices
  // Transmit range index
  if (dh <= 2500.0) {
    txrange = 0;
  } else {  // (dh > 2500.0)
    txrange = 1;
  }

  // Midpoint local time index
  if ((1 <= hour) && (hour < 4)) {
    mplt = 0;
  } else if ((4 <= hour) && (hour < 7)) {
    mplt = 1;
  } else if ((7 <= hour) && (hour < 10)) {
    mplt = 2;
  } else if ((10 <= hour) && (hour < 13)) {
    mplt = 3;
  } else if ((13 <= hour) && (hour < 16)) {
    mplt = 4;
  } else if ((16 <= hour) && (hour < 19)) {
    mplt = 5;
  } else if ((19 <= hour) && (hour < 22)) {
    mplt = 6;
  } else if ((22 <= hour) || (hour < 1)) {
    mplt = 7;
  }

  gn.lat = std::fabs(gn.lat);

  // geomagnetic index
  if (77.5 * kDegToRad <= gn.lat) {
    gmlat = 0;
  } else if ((72.5 * kDegToRad <= gn.lat) && (gn.lat < 77.5 * kDegToRad)) {
    gmlat = 1;
  } else if ((67.5 * kDegToRad <= gn.lat) && (gn.lat < 72.5 * kDegToRad)) {
    gmlat = 2;
  } else if ((62.5 * kDegToRad <= gn.lat) && (gn.lat < 67.5 * kDegToRad)) {
    gmlat = 3;
  } else if ((57.5 * kDegToRad <= gn.lat) && (gn.lat < 62.5 * kDegToRad)) {
    gmlat = 4;
  } else if ((52.5 * kDegToRad <= gn.lat) && (gn.lat < 57.5 * kDegToRad)) {
    gmlat = 5;
  } else if ((47.5 * kDegToRad <= gn.lat) && (gn.lat < 52.5 * kDegToRad)) {
    gmlat = 6;
  } else if ((42.5 * kDegToRad <= gn.lat) && (gn.lat < 47.5 * kDegToRad)) {
    gmlat = 7;
  } else if (42.5 * kDegToRad > gn.lat) {
    return 0.0;  // Nothing more to do return 0.0 as Lh
  }

  // Testing
  if (kBarf) {
    std::printf("\nMSFSS: Lh[%d][%d][%d][%d] %f CP.L.lat %f CP.L.lng %f \n",
                txrange, season, gmlat, mplt, lh[txrange][season][gmlat][mplt],
                cp.l.lat, cp.l.lng);
    std::printf("MSFSS: Geomag Lat %f (deg)\n", gn.lat * kRadToDeg);
    std::printf("MSFSS: MidPath hour %d\n", hour);
  }
  // Testing

  // Lh[transmission range][season][geomagnetic latitude][mid-path local time]
  return lh[txrange][season][gmlat][mplt];
}

// WhatSeasonforLh() - Determines the index into the Lh array dependent on
//   the month and latitude.
//
//   INPUT
//     Location L - location of interest
//     int month - month index
//
//   OUTPUT
//     returns the season
static int WhatSeasonforLh(Location l, int month) {
  // Initialise to prevent warning C4701: potentially uninitialized local
  // variable 'season' used
  int season = kWinter;

  if (l.lat >= 0) {  // Northern hemisphere and the equator
    switch (month) {
      case kDec:
      case kJan:
      case kFeb:
        season = kWinter;
        break;
      case kMar:
      case kApr:
      case kMay:
      case kSep:
      case kOct:
      case kNov:
        season = kEquinox;
        break;
      case kJun:
      case kJul:
      case kAug:
        season = kSummer;
        break;
    }
  } else {  // Southern hemisphere
    switch (month) {
      case kJun:
      case kJul:
      case kAug:
        season = kWinter;
        break;
      case kMar:
      case kApr:
      case kMay:
      case kSep:
      case kOct:
      case kNov:
        season = kEquinox;
        break;
      case kDec:
      case kJan:
      case kFeb:
        season = kSummer;
        break;
    }
  }

  return season;
}

// SmallestCPfoF2() - Determines the smallest Control point foF2
//
//   INPUT
//     PathData path
//
//   OUTPUT
//     returns the index to the control point with the smallest foF2
//
//   SUBROUTINES
//     None
static int SmallestCPfoF2(const PathData& path) {
  // Initialise to prevent warning C4701: potentially uninitialized local
  // variable 'temp' used
  int temp = 0;
  int i, j;
  int idx[5] = {0, 1, 2, 3, 4};  // This is what will change.

  // Sort by brute force
  for (i = 0; i < 5; i++) {
    for (j = 0; j < 5; j++) {
      if (path.cp[idx[i]].fof2 > path.cp[idx[j]].fof2) {
        temp = idx[i];
        idx[i] = idx[j];
        idx[j] = temp;
      }
    }
  }

  // return the last non zero index
  for (i = 0; i < 5; i++) {
    if (idx[i] != 0.0) temp = idx[i];
  }

  return temp;
}

// AntennaGain() - Finds the antenna gain at the desired elevation, delta
//
//   INPUT
//     PathData path
//     Antenna Ant
//     double delta
//
//   OUTPUT
//     returns the interpolated antenna gain at the desired elevation, delta
//
//   SUBROUTINES
//     Bearing()
//     BilinearInterpolation()
double AntennaGain(const PathData& path, const Antenna& ant, double delta,
                   int direction) {
  // The structure Antenna Ant is used to tell the subroutine which antenna to
  // calculate.
  // Initialise to prevent warning C4701: potentially uninitialized local
  // variable 'B' used
  double b = 0.0;         // Bearing from transmitter to receiver
  double c;               // fractional column (azimuth)
  double r;               // fractional row (elevation)
  double ll, lr, ur, ul;  // Neighboring gain values
  double g;               // Interpolated gain

  int delta_l, delta_u;  // Upper and lower elevation indices
  int bl, br;            // Left and right bearing indices

  int i, freq_index;
  double min_freq_delta, freq_delta;

  freq_index = 0;
  // If we have pattern data for multiple frequencies, find the index of the
  // frequency closest to the path.frequency.
  if (ant.freqn > 1) {
    min_freq_delta = DBL_MAX;
    for (i = 0; i < ant.freqn; i++) {
      freq_delta = std::fabs(ant.freqs[i] - path.frequency);
      if (freq_delta < min_freq_delta) {
        min_freq_delta = freq_delta;
        freq_index = i;
      }
    }
  }

  // The elevations and azimuths have to be in degrees because the antenna
  // pattern is indexed in degrees.

  // delta is in radians convert to degrees
  delta = delta * kRadToDeg;
  // The angle of a very long hop can be just below the horizon. The pattern
  // starts at 0 degrees.
  if (delta < 0.0) delta = 0.0;

  // Determine the bearing
  // From the tx to rx.
  if (direction == kTxToRx) {
    b = Bearing(path.l_tx, path.l_rx, path.sorl) * kRadToDeg;  // degrees
  } else if (direction == kRxToTx) {
    b = Bearing(path.l_rx, path.l_tx, path.sorl) * kRadToDeg;  // degrees
  }

  // Now determine the gain at the elevation, delta
  // Find the indices to determine the neighbors for the gain interpolation.
  delta_u = static_cast<int>(std::ceil(delta));
  delta_l = static_cast<int>(std::floor(delta));

  // The bearing might wrap around.
  br = static_cast<int>(std::ceil(b)) % 360;
  bl = static_cast<int>(std::floor(b)) % 360;

  // Identify the neighbors.
  ll = ant.pattern[freq_index][bl][delta_l];
  lr = ant.pattern[freq_index][br][delta_l];
  ul = ant.pattern[freq_index][bl][delta_u];
  ur = ant.pattern[freq_index][br][delta_u];

  // Determine the fractional column and row.
  // The distance between indices is fixed at 1 degree.
  r = delta - static_cast<int>(delta);  // The fractional part of the row
  c = b - static_cast<int>(b);          // The fractional part of the column

  g = BilinearInterpolation(ll, lr, ul, ur, r, c);

  // printf("\nPath freq: %.3fMHz Pattern.freq: %.3fMHz (Index = %d)\n",
  // path.frequency, Ant.freqs[freqIndex], freqIndex); printf("Bearing: %.3f
  // deg Elevation: %.3fdeg\n", B, delta);
  // printf("LL:%.3f LR: %.3f UL: %.3f UR: %.3f\n", LL, LR, UL, UR);
  // printf("Gain:%.3f\n", G);

  return g;
}

// ZeroCP() - Initializes (zeros) the control point
//
//   INPUT
//     struct ControlPoint *CP
//
//   OUTPUT
//     struct ControlPoint *CP
//
//   SUBROUTINES
//     None
void ZeroCP(ControlPt* cp) {
  cp->l.lat = 0.0;
  cp->l.lng = 0.0;
  cp->distance = 0.0;
  cp->foe = 0.0;
  cp->fof2 = 0.0;
  cp->m3kf2 = 0.0;
  cp->fh[kHr300Km] = 0.0;
  cp->dip[kHr300Km] = 0.0;
  cp->fh[kHr100Km] = 0.0;
  cp->dip[kHr100Km] = 0.0;
  cp->sun.lsn = 0.0;
  cp->sun.lsr = 0.0;
  cp->sun.lss = 0.0;
  cp->sun.sza = 0.0;
  cp->sun.decl = 0.0;
  cp->sun.eot = 0.0;
  cp->sun.sha = 0.0;
  cp->sun.ha = 0.0;
  cp->ltime = 0.0;
  cp->hr = 0.0;
}

// The routine finds the penetration points as described initially in the long
// model As is done in the long model use the control points as penetration
// points There are twice as many penetration points as there are hops.
static double PenetrationPoints(PathData* path, double noh, double hr,
                                double fv) {
  ControlPt pp[2];  // Temp

  double dh;
  double delta;
  double aoi90;
  double phi;
  double dh90;
  // double fv;
  double at_sum = 0.0;
  double fracd;

  int i;

  // Hop distance
  dh = path->distance / (noh + 1.0);

  // Determine the elevation angle
  delta = ElevationAngle(dh, hr);

  // Determine the angle of incidence 90 km penetration points
  aoi90 = IncidenceAngle(delta, 90.0);

  // Determine where the rays penetrate the 90 km height to calculate the dips.
  // Find the 90-km height half-hop distance.
  phi = (kPi / 2.0 - delta - aoi90);

  // Hop distance
  dh90 = kEarthRadius * phi;

  // Vertical-incidence frequency
  // fv = path->frequency*cos(aoi90);

  at_sum = 0.0;  // Declare and initialize the absorption term sum

  for (i = 0; i <= noh; i++) {  // 90-km penetration points

    // Calculate the penetration points in pairs because the fractional distance
    // is determined a little different for each end.

    // Zero the elements of the two penetration points for ith hop
    ZeroCP(&pp[kTxEnd]);
    ZeroCP(&pp[kRxEnd]);

    // There are two control points per hop.
    // First the end nearest the tx for this hop.
    fracd = (i * dh + dh90) / path->distance;
    GreatCirclePoint(path->l_tx, path->l_rx, &pp[kTxEnd], path->distance,
                     fracd);
    CalculateCPParameters(path, &pp[kTxEnd]);

    pp[kTxEnd].hr = 90.0;

    // Calculate the absortion term for the ith hop penetration point
    // closest to the transmitter and add it to the running absoption term sum
    at_sum += AbsorptionTerm(pp[kTxEnd], path->month, fv);

    // Next the end nearest to the receiver for this hop
    fracd = ((i + 1) * dh - dh90) / path->distance;
    GreatCirclePoint(path->l_tx, path->l_rx, &pp[kRxEnd], path->distance,
                     fracd);
    CalculateCPParameters(path, &pp[kRxEnd]);

    pp[kRxEnd].hr = 90.0;

    // Calculate the absortion term for the ith hop penetration point
    // closest to the receiver and add it to the running absoption term sum
    at_sum += AbsorptionTerm(pp[kRxEnd], path->month, fv);
  }

  // Return the Ave of the absorption over all penetration points
  return at_sum / (2.0 * (noh + 1));
}
