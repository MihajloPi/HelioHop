#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// Testing
// This turns diagnostic prints off (FALSE) and on (TRUE)
constexpr bool kBarf = false;
// #define kBarf TRUE
constexpr bool kBarfcp = false;
// Testing

constexpr double kNoIl = -0.17;

// Control point array, CP, defines to enhance readability.
constexpr int kMaxCp = 28;  // There are a potential 26 90 km penetration points
                            // and 2 control points from Table 1a.
constexpr int kTdM2 = 26;   // For this routine this will be the index to the
                            // Control point at T + d0/2.
constexpr int kRdM2 = 27;   // For this routine this will be the index to the
                            // Control point at R - d0/2.

// Define for FindfL()
constexpr int kNoTime = 99;

// Define for WinterAnomaly()
constexpr int kSouth = 1;
constexpr int kNorth = 0;

static void FindMUFsandfM(PathData* path, ControlPt cp[kMaxCp][24], int hops,
                          double dh);
static void FindfL(PathData* path, ControlPt cp[kMaxCp][24], int hops,
                   double dh, double ptick, double fh, double i90);
static double WinterAnomaly(double lat, int month);
static void CopyCP(const ControlPt& this_cp, ControlPt* that_cp);
// Testing
static int Hours(double time);
static int TimeMinutes(double time);
// Testing

// Testing
static void PrintControlPointData(const ControlPt& cp, int i, int j);
static int Degrees(double coord);
static int Minutes(double coord);
static int Seconds(double coord);
// Testing

// MedianSkywaveFieldStrengthLong() - Determines the signal strength for
//   paths greater than 9000 km in accordance with P.533-12 Section 5.3
//   "Paths longer than 7000 km". This routine is patterned after the FTZ()
//   method found in REC533(). The basis of this routine here and in the
//   algorithm in P.533-12 is from work by Thomas Dambolt and Peter
//   Suessman.
//
//    INPUT
//      PathData *path
//
//    OUTPUT
//      path->el - Median field strength (dB(1uV/m))
//
//    SUBROUTINES
//      ElevationAngle()
//      ZeroCP()
//      GreatCirclePoint()
//      CalculateCPParameters()
//      AntennaGain08()
//      findfM()
//      findfL()
void MedianSkywaveFieldStrengthLong(PathData* path) {
  int n, i, j;  // Temp
  int hour;     // Temp

  // fL Calculation
  int nl;          // Number of hops
  double delta_l;  // Elevation angle
  double dl;       // Hop distance

  // fM Calculation
  int nm;          // Number of hops
  double delta_m;  // Elevation angle
  double dm;       // Hop distance

  double hr;   // Mirror reflection height
  double pt;   // Transmitter power
  double i90;  // Angle of incidence at a height of 90 km

  double psi;
  double phi;   // 90 km penetration angle
  double dh90;  // 90 km penetration distance

  double fracd;  // fractional distance
  double f;      // path->frequency
  double etl;    // Resultant median field strength
  double d;      // Path distance for focus gain term

  double elevation;  // Antenna elevation

  ControlPt cp[kMaxCp][24];  // Temp

  // Initialize variables
  elevation = 2.0 * kPi;

  // This procedure applies only to paths greater than 7000 km.
  //   i)  For paths greater than 7000 km the field strength is interpolated
  //       with the short (< 7000 km) path method.
  //   ii) For paths greater than 9000 km this is the only method used
  if (path->distance >= 7000.0) {
    // For both the fM and fL calculation the reflection height is 300 km
    hr = 300.0;

    // fL Calculation Geometry
    // The following determines the hops for the penetration points
    // The number of hops is determined by finding equal hops
    // that are 3000 km or less
    for (n = 0; path->distance / (n + 1.0) > 3000.0; n++);

    // Number of hops
    nl = n;

    // Hop distance
    dl = path->distance / (nl + 1.0);

    // Determine the elevation angle for fL hops
    delta_l = ElevationAngle(dl, hr);

    // fM Calculation Geometry
    // The following determines the hops for the control points
    // The number of hops is determined by finding equal hops
    // that are 4000 km or less. For this calculation the minimum
    // elevation angle is taken into account. If the hops are
    // determineded to be 4000 km or less and the elevation angle is
    // found to be below the minimum another hop is added
    for (n = 0; path->distance / (n + 1.0) > 4000.0; n++);

    // Number of hops
    nm = n;

    // Hop distance
    dm = path->distance / (nm + 1.0);

    // Determine the elevation angle
    delta_m = ElevationAngle(dm, hr);

    // Is the calculated elevation angle more than the minimum
    if (delta_m < kMinEleAngleLong * kDegToRad) {
      nm += 1;  // Add a hop

      // Hop distance
      dm = path->distance / (nm + 1.0);
      // Elevation angle
      delta_m = ElevationAngle(dm, hr);
    }

    // Control and Penetration point initialization for the reference
    // frequencies
    //
    // For the fL calculation, there will be required 24 hours of data at the
    // locations of interest. Both the calculation of the upper and lower
    // reference frequencies, fM and fL respectively, require 24 hours of data.
    // For the calculation of fM, the 24 hours of data are required at the
    // control points described in Table 1a) P.533-12.
    // For the calculation of fL, the 24 hours of data are required at the 90 km
    // penetration points. There are potentially 13 hops tx to rx since the
    // circumference of the earth is 40,075.16 and the hop length for this
    // routine is 3000. For every hop there are two penetrations of the 90 km D
    // layer. Consequently, 24 x 2 (fM) and 24 x 26 (fL) control points are
    // needed.
    // Therefore, for this calculation 24 x 15 control points are required.

    // Determine the 90 km penetration points
    i90 = IncidenceAngle(delta_l, 90.0);

    // Determine where the rays penetrate the 90 km height to calculate the
    // dips. Find the 90-km height half-hop distance.
    phi = (kPi / 2.0 - delta_l - i90);

    dh90 = kEarthRadius * phi;

    // The path structure is used to determine the data at the control points
    // Store the path->hour
    hour = path->hour;

    for (j = 0; j < 24; j++) {  // hours

      path->hour = j;

      for (i = 0; i <= nl; i++) {  // 90-km penetration points

        // Zero the elements of the two control points
        ZeroCP(&cp[2 * i][j]);
        ZeroCP(&cp[(2 * i) + 1][j]);

        // There are two control points per hop.
        // First the end nearest the tx for this hop.
        fracd = (i * dl + dh90) / path->distance;
        GreatCirclePoint(path->l_tx, path->l_rx, &cp[2 * i][j], path->distance,
                         fracd);
        CalculateCPParameters(path, &cp[2 * i][j]);

        cp[2 * i][j].hr = 90.0;

        // Next the end nearest to the receiver for this hop
        fracd = ((i + 1) * dl - dh90) / path->distance;
        GreatCirclePoint(path->l_tx, path->l_rx, &cp[(2 * i) + 1][j],
                         path->distance, fracd);
        CalculateCPParameters(path, &cp[(2 * i) + 1][j]);

        cp[(2 * i) + 1][j].hr = 90.0;

      }  // (i=0; i < n; i++)

      // Initialize control points (T + d0/2 & R - d0/2) from Table 1a) as the
      // last two control points in the array. First determine the fractional
      // distances and then find the point on the great circle between tx and
      // rx.
      fracd = (1.0 /
               (2.0 *
                (nm + 1)));  // T + d0/2 as a fraction of the total path length
      GreatCirclePoint(path->l_tx, path->l_rx, &(cp[kTdM2][j]), path->distance,
                       fracd);
      fracd = (1.0 - (1.0 / (2.0 * (nm + 1))));  // R - d0/2 as a fraction of
                                                 // the total path length
      GreatCirclePoint(path->l_tx, path->l_rx, &(cp[kRdM2][j]), path->distance,
                       fracd);
      // All distances for the control points are relative to the tx.

      // Find foF2, M(3000)F2 and foE these control points.
      CalculateCPParameters(path, &cp[kTdM2][j]);
      CalculateCPParameters(path, &cp[kRdM2][j]);

      cp[kTdM2][j].x = 0.0;
      cp[kTdM2][j].foe = 0.0;
      cp[kTdM2][j].hr = 300.0;  // For this calculation the reflection height is
                                // fixed at 300 km.

      cp[kRdM2][j].x = 0.0;
      cp[kRdM2][j].foe = 0.0;
      cp[kRdM2][j].hr = 300.0;  // For this calculation the reflection height is
                                // fixed at 300 km.

    }  // (j=0; j<24; j++)

    // Restore the path->hour
    path->hour = hour;

    // End control point initialization for the reference frequencies.
    // The data is now available in the control point array, CP, for the
    // calculation of the reference frequencies.

    // Find the virtual slant range (19)
    psi = dm / (2.0 * kEarthRadius);
    path->ptick = std::fabs(2.0 * kEarthRadius *
                            (std::sin(psi) / std::cos(delta_m + psi))) *
                  (nm + 1.0);

    // Free space field strength
    path->e0 = 139.6 - 20.0 * std::log10(path->ptick);

    path->gtl = AntennaGain08(*path, path->a_tx, kTxToRx, &elevation);

    // Focusing on long distance gain limited to 15 dB
    d = path->distance;

    path->gap =
        Min(10.0 * std::log10(d / (kEarthRadius *
                                   std::fabs(std::sin(d / kEarthRadius)))),
            15.0);

    path->ly = kNoIl;

    // Transmitter power dB (1kW)
    pt = path->txpower;

    // Mean gyrofrequency
    path->fh = (cp[kTdM2][path->hour].fh[kHr300Km] +
                cp[kRdM2][path->hour].fh[kHr300Km]) /
               2.0;

    // Find the MUF fM
    FindMUFsandfM(path, cp, nm, dm);

    // Lower frequency
    FindfL(path, cp, nl, dl, path->ptick, path->fh, i90);

    f = path->frequency;

    // Calculate Etl in sections
    etl = (std::pow((path->fl + path->fh), 2) / std::pow((f + path->fh), 2)) +
          (std::pow((f + path->fh), 2) / std::pow((path->fm + path->fh), 2));
    etl = etl * (std::pow((path->fm + path->fh), 2) /
                 ((std::pow((path->fm + path->fh), 2)) +
                  std::pow((path->fl + path->fh), 2)));

    path->f = 1.0 - etl;

    etl = path->e0 * (1.0 - etl);
    etl = etl - 30.0 + pt + path->gtl + path->gap - path->ly;
    path->el = etl;

    // End of the calculation for paths greater than 7000 km

    // In the case that the path is greater than 9000 km, this is the only
    // method that is used so set the path parameters appropriately
    if (path->distance > 9000.0) {
      // The elevation angle for the fM calculation is what reperesents the long
      // path
      path->ele = delta_m;

      // Copy the control points to the path structure
      CopyCP(cp[kRdM2][path->hour], &path->cp[kRd02]);
      CopyCP(cp[kTdM2][path->hour], &path->cp[kTd02]);

      // Copy the two extreme penetration points to control points in the path
      // structure
      CopyCP(cp[0][path->hour], &path->cp[kT1k]);
      CopyCP(cp[2 * nl][path->hour], &path->cp[kR1k]);

      // Path dmax
      path->dmax = 4000.0;
    }

    // Testing
    if (kBarf) {
      std::printf("\nP533 MSFSL: Mean gyro frequency (fH) %f\n", path->fh);
      std::printf(
          "P533 MSFSL: Virtual slant range angle using fM parameters (psi) "
          "%f\n",
          psi);
      std::printf(
          "P533 MSFSL: Virtual slant range using fM parameters (ptick) %f\n",
          path->ptick);
      std::printf(
          "\nP533 MSFSL: reflection height (hr) %f for both fL and fM "
          "calculations\n",
          hr);
      std::printf("\nP533 MSFSL: number of penetration points (2*(nL+1)) %d\n",
                  2 * (nl + 1));
      std::printf("P533 MSFSL: hop distance for penetration points (dhL) %f\n",
                  dl);
      std::printf(
          "P533 MSFSL: elevation angle for dh and hr above (deltaL) %f\n",
          delta_l);
      std::printf("\nP533 MSFSL: number of hops for fM calculation (nM+1) %d\n",
                  (nm + 1));
      std::printf(
          "P533 MSFSL: hop distance (dM) for control points T+dM/2 and R-dM/2 "
          "(dM) %f\n",
          dm);
      std::printf(
          "P533 MSFSL: elevation angle for dh and hr above (deltaM) %f\n",
          delta_m);

      for (i = 0; i <= nl; i++) {  // 90-km penetration points
        std::printf("\nP533 MSFSL: Hop number (i) %d\n", i);
        PrintControlPointData(cp[(2 * i)][hour], 2 * i, hour);
        PrintControlPointData(cp[(2 * i) + 1][hour], (2 * i) + 1, hour);
      }

      std::printf("\nP533 MSFSL: Control Points (T + dM/2 & R - dM/2)\n");
      PrintControlPointData(cp[kTdM2][hour], kTdM2, hour);
      PrintControlPointData(cp[kRdM2][hour], kRdM2, hour);

      std::printf("\nP533 MSFSL: Incident angle (i90) %f\n", i90);
      std::printf("P533 MSFSL: 90-km height half-hop angle (phi) %f\n", phi);
      std::printf("P533 MSFSL: 90-km height half-hop distance (dh90) %f\n",
                  dh90);
      std::printf("P533 MSFSL: Hop distance (dM) %f\n", dm);

      std::printf("\n");
    }
    // Testing

    return;

  }  // (path->distance >= 7000.0)
}

static void FindMUFsandfM(PathData* path, ControlPt cp[kMaxCp][24], int hops,
                          double dm) {
  static_cast<void>(hops);  // To avoid unused parameter warning

  // FindfM() Finds the upper reference frequency, fM, from 24 hours of
  // calculated MUFs. Determines the basic and operation MUFs for the long
  // path. This routine also finds the 10% and 90% decile values for the MUF
  //
  //    INPUT
  //      PathData *path
  //      ControlPt cp[kMaxCp][24] - 24 hours of control point data
  //      int hops - Number of hops
  //      double dh - hop length
  //
  //    OUTPUT
  //      path->bmuf
  //      path->muf50
  //      path->muf10
  //      path->muf90
  //      path->opmuf
  //      path->opmuf10
  //      path->opmuf90
  //      path->fm
  //
  //    SUBROUTINES
  //      Bearing()
  //      FindfoF2var()

  int t;  // Local time counter
  int n;  // Local counters

  double f4[2];   // F2(4000)MUF at the control points
  double fz[2];   // F2(Zero)MUF at the control points
  double fd;      // Distance reduction factor
  double deltal;  // lower decile of MUF
  double deltau;  // Upper decile of MUF

  int decile;      // decile flag
  int smaller_cp;  // Index that indicates the control point where the smaller
                   // basic MUF

  double fbm_min[2];  // The lowest value of f4 in 24 hours at control points

  // Values used in the determination of k
  double w[2] = {0.1, 0.2};
  double x[2] = {1.2, 0.2};
  double y[2] = {0.6, 0.4};
  double a;           // Azimuth at the midpoint
  double ew;          // Interpolation value to fine W, X and Y
  double iw, ix, iy;  // Interpolated values of W, X and Y respectively
  double fbm[2][24];  // F2(D)MUF at the control points for 24 hours

  int noon[2];  // temp local noon index

  // The folowing equation for fD comes from
  // "Predicting the Performance of BAND 7 Communications Systems Using
  // Electronic Computers" NBS Report 7619, D. Lucas, 1963. The coefficients
  // have been changed for hop distances in km. See page 92 step 12 in section
  // "IX Mathmatical Expressions"

  // Calculate fD "Distance reduction factor"
  fd = ((((((-2.40074637494790e-24 * dm + 25.8520201885984e-21) * dm +
            -92.4986988833091e-18) *
               dm +
           102.342990689362e-15) *
              dm +
          22.0776941764705e-12) *
             dm +
         87.4376851991085e-9) *
            dm +
        29.1996868566837e-6) *
       dm;

  // What is the index that will be local noon (UTC) at the T + d0/2 and R -
  // d0/2? The lat and lng of the control points are all the same so the hour is
  // arbitrarily so use 1 Subtract one from the value noon[*] since it will be
  // used as an index and not a countable hour
  noon[0] = static_cast<int>(12.0 - cp[kTdM2][1].l.lng / (15.0 * kDegToRad)) -
            1;  // The longitude is subtracted from 12 because W is negative
  noon[1] =
      static_cast<int>(12.0 - cp[kRdM2][1].l.lng / (15.0 * kDegToRad)) - 1;  //

  // Roll over the time
  noon[0] = (noon[0] + 24) % 24;
  noon[1] = (noon[1] + 24) % 24;

  // Initialize the variables to find the minimum MUF in 24 hours.
  fbm_min[0] = 100.0;
  fbm_min[1] = 100.0;
  for (t = 0; t < 24; t++) {
    // Calculate F2(4000)MUF
    f4[0] = 1.1 * cp[kTdM2][t].fof2 * cp[kTdM2][t].m3kf2;
    // Calculate F2(ZERO)MUF
    fz[0] = cp[kTdM2][t].fof2 + 0.5 * cp[kTdM2][t].fh[kHr300Km];

    // Calculate the Basic MUF
    fbm[0][t] = fz[0] + (f4[0] - fz[0]) * fd;
    fbm_min[0] = Min(fbm[0][t], fbm_min[0]);

    // Calculate F2(4000)MUF
    f4[1] = 1.1 * cp[kRdM2][t].fof2 * cp[kRdM2][t].m3kf2;
    // Calculate F2(ZERO)MUF
    fz[1] = cp[kRdM2][t].fof2 + 0.5 * cp[kRdM2][t].fh[kHr300Km];

    fbm[1][t] = fz[1] + (f4[1] - fz[1]) * fd;
    fbm_min[1] = Min(fbm[1][t], fbm_min[1]);
  }

  // Before proceeding, finding the forward azimuth at the midpoint is required.
  // The azimuth is used to interpolate the W, X and Y values to calculate k.
  a = Bearing(path->cp[kMp].l, path->l_rx, kShortPath);

  // Now use A to interpolate the W, X and Y values.
  if (a > kPi) {
    a -= kPi;
  }
  if (a >= kPi / 2.0) {
    a -= kPi / 2.0;
  } else {
    a = kPi / 2.0 - a;
  }

  ew = a / (kPi / 2.0);
  iw = w[0] * (1.0 - ew) + w[1] * ew;  // Interpolated W
  iy = y[0] * (1.0 - ew) + y[1] * ew;  // Interpolated Y
  ix = x[0] * (1.0 - ew) + x[1] * ew;  // Interpolated X

  // fBM,min has been determined for both control points now k
  for (n = 0; n < 2; n++) {
    // determine k
    path->k[n] =
        1.2 + iw * (fbm[n][path->hour] / fbm[n][noon[n]]) +
        ix * (std::pow((fbm[n][noon[n]] / fbm[n][path->hour]), 1.0 / 3.0) -
              1.0) +
        iy * std::pow((fbm_min[n] / fbm[n][noon[n]]), 2);
  }

  // Testing
  if (kBarf) {
    std::printf("\nMUF calculation parameters\n");
    std::printf("P533 MSFSL: F2(D)MUF @ T+dM/n (fBM) %f\n", fbm[0][path->hour]);
    std::printf("P533 MSFSL: F2(D)MUF @ R-dM/n (fBM) %f\n", fbm[1][path->hour]);
    std::printf("P533 MSFSL: F2(ZERO)MUF @ T+dM/n (fz) %f\n", fz[0]);
    std::printf("P533 MSFSL: F2(ZERO)MUF @ R-dM/n (fz) %f\n", fz[1]);
    std::printf("P533 MSFSL: Distance reduction factor (fD) %f\n", fd);
    // printf(  "P533 MSFSL: hop length factor (z) %f\n", z);

    std::printf("\nP533 MSFSL FindfM: (EW) %f\n", ew);
    std::printf("P533 MSFSL FindfM: (A) %f\n", a);
    std::printf("P533 MSFSL FindfM: Interpolated W (IW) %f\n", iw);
    std::printf("P533 MSFSL FindfM: Interpolated Y (IY) %f\n", iy);
    std::printf("P533 MSFSL FindfM: Interpolated X (IX) %f\n", ix);
    for (n = 0; n < 24; n++)
      std::printf("P533 MSFSL FindFM: fBM[T+dM/2][%d] %f\n", n, fbm[0][n]);
    for (n = 0; n < 24; n++)
      std::printf("P533 MSFSL FindFM: fBM[R-dM/2][%d] %f\n", n, fbm[1][n]);
    std::printf("P533 MSFSL FindFM: noon @ T + dM/2 %d\n", noon[0]);
    std::printf("P533 MSFSL FindFM: noon @ R - dM/2 %d\n", noon[1]);
    std::printf("P533 MSFSL FindFM: fBM,noon[T+dM/2] %f\n", fbm[0][noon[0]]);
    std::printf("P533 MSFSL FindFM: fBM,noon[R-dM/2] %f\n", fbm[1][noon[1]]);
    std::printf("P533 MSFSL FindFM: fBM,min[T+dM/2] %f\n", fbm_min[0]);
    std::printf("P533 MSFSL FindFM: fBM,min[R-dM/2] %f\n", fbm_min[1]);
    std::printf("P533 MSFSL FindfM: path->K[T+dM/2] %f\n", path->k[0]);
    std::printf("P533 MSFSL FindfM: path->K[R-dM/2] %f\n", path->k[1]);
    std::printf("P533 MSFSL FindfM: path->K[T+dM/2]*fBM[T + dM/2] %f\n",
                path->k[0] * fbm[0][path->hour]);
    std::printf("P533 MSFSL FindfM: path->K[R-dM/2]*fBM[R - dM/2] %f\n",
                path->k[1] * fbm[1][path->hour]);
  }
  // Testing

  path->fm =
      Min(path->k[0] * fbm[0][path->hour], path->k[1] * fbm[1][path->hour]);

  // Before leaving this routine determine if any of the other MUF parameters
  // should be set
  if (path->distance > 9000) {
    smaller_cp = 99;  // Initialize smallerCP
    if (fbm[0][path->hour] < fbm[1][path->hour]) {
      smaller_cp = kTdM2;
      smaller_cp = 26;
      // This is the Basic MUF for the path if the path is greater than 9000 km,
      // otherwise it is calculated in MUFBasic()
      if (path->distance > 9000) path->bmuf = fbm[0][path->hour];
    } else if (fbm[0][path->hour] >= fbm[1][path->hour]) {
      smaller_cp = kRdM2;
      smaller_cp = 27;
      // This is the Basic MUF for the path if the path is greater than 9000 km,
      // otherwise it is calculated in MUFBasic()
      if (path->distance > 9000) path->bmuf = fbm[1][path->hour];
    }

    // Determine the MUF deciles
    decile = kDl;  // Lower MUF decile
    // Find the deltal in the fof2var array
    deltal = FindfoF2var(*path, cp[smaller_cp][path->hour].ltime,
                         cp[smaller_cp][path->hour].l.lat, decile);

    decile = kDu;  // Upper MUF decile
    // Find the deltau in the fof2var array
    deltau = FindfoF2var(*path, cp[smaller_cp][path->hour].ltime,
                         cp[smaller_cp][path->hour].l.lat, decile);

    // Determine the decile MUFs
    path->muf50 = path->bmuf;
    path->muf10 = path->muf50 * deltau;
    path->muf90 = path->muf50 * deltal;

    // Operation MUF and decile Operation MUF
    path->opmuf = path->fm;
    path->opmuf10 = path->opmuf * deltau;  // largest 10% OPMUF
    path->opmuf90 = path->opmuf * deltal;  // largest 90% OPMUF
  }

  return;
}

static void FindfL(PathData* path, ControlPt cp[kMaxCp][24], int hops,
                   double dh, double ptick, double fh, double i90) {
  static_cast<void>(dh);  // To avoid unused parameter warning

  // FindfL() - Determines the lower reference frequency from 24 hours of
  //   solar zenith angles.
  //
  //   INPUT
  //     PathData *path
  //     ControlPt cp[kMaxCp][24] - 24 hours of control point data including
  //       solar zenith angles
  //     int hops - Number of hops
  //     double dh - Hop distance
  //     double ptick - Slant range
  //     double fH - Mean gyrofrequency
  //     double i90 - Incident angle at 90 km
  //
  //   OUTPUT
  //     return fL the upper reference frequency
  //
  //   SUBROUTINE
  //     WinterAnomaly()

  // Winter-anomaly factor
  double aw;

  double sum_cos_chi[24];
  double fln;
  double fl[24];
  double chi;  // solar zenith angle
  double dt;   // Temp

  int month;  // month index for readability
  int i;
  int t;   // Time index
  int tr;  // Time that requires special treatment
  int prev, now;

  // For readability
  month = path->month;

  for (t = 0; t < 24; t++) {
    sum_cos_chi[t] = 0;
    for (i = 0; i < 2 * (hops + 1); i++) {
      chi = cp[i][t].sun.sza;
      dt = std::cos(chi);
      if ((chi > 0.0) && (chi < kPi / 2.0)) {
        // Sum the control points
        sum_cos_chi[t] += std::sqrt(std::cos(chi));
      }
    }
  }

  // Determine winter-anomaly factor, Aw at the path mid-point
  aw = WinterAnomaly(path->cp[kMp].l.lat, month);

  fln = std::sqrt(path->distance / 3000.0);

  // Calculate all 24 values of the LUF first
  // This is necessary first so that we can find the transition of the LUF from
  // day-to-night and not the night-to-day transition.
  // Note: For this calculation the SSN can be greater than kMaxSsn
  for (i = 0; i < 24; i++) {  // Calculate fL for 24 hours
    fl[i] = Max((5.3 * std::sqrt(((1.0 + 0.009 * path->ssn) * sum_cos_chi[i]) /
                                 (std::cos(i90) * std::log(9.5e6 / ptick))) -
                 fh) *
                    (aw + 1.0),
                fln);
  }

  tr = kNoTime;  // Initialize the reference time indicator.

  // Testing
  if (kBarf) {
    for (i = 0; i < 24; i++)
      std::printf("P533 MSFSL Before tr FindfL: (fL[%d]) %f\n", i, fl[i]);
  }
  // Testing

  // Find the first local time that fL[i] <= 2.0*fLN decay from day-LUF to
  // night-LUF
  for (now = 0; now < 24; now++) {  // Calculate fL for 24 hours
    prev = ((now - 1) + 24) % 24;   // Find the previous time and roll over

    if (tr == kNoTime) {  // only find one reference time in 24 hours
      if ((fl[prev] >= 2.0 * fln) &&
          (fl[now] <=
           2.0 * fln)) {  // Find a time where the LUF is decreasing into night
        tr = now;
        dt = (2.0 * fln - fl[tr]) / (fl[prev] - fl[tr]);
        fl[tr] = 0.7945 * fl[prev] * (dt * (1.0 - 0.7945) + 0.7945);
        if (fl[now] < fl[tr]) {
          fl[now] = fl[tr];
        }
      }
    }
  }

  if (tr != kNoTime) {
    for (i = 1; i < 4; i++) {
      now = ((tr + i) + 24) % 24;  // Find now and roll over

      prev = ((now - 1) + 24) % 24;  // Find previous time and roll over

      fl[now] = Max(fl[prev] * 0.7945, fl[now]);
    }
  } else {
    // If tr can't be found
    // Nothing else to do here
  }

  // Testing
  if (kBarf) {
    for (i = 0; i < 24; i++)
      std::printf("P533 MSFSL After tr FindfL: (fL[%d]) %f\n", i, fl[i]);
    std::printf("\nP533 MSFSL FindfL: winter-anomaly factor (Aw) %f\n", aw);
    std::printf("P533 MSFSL FindfL: (fLN) %f\n", fln);
    for (i = 0; i < 24; i++)
      std::printf("P533 MSFSL FindfL: (SumCosChi[%d]) %f\n", i, sum_cos_chi[i]);
    std::printf("\n");
  }
  // Testing

  // Find fL[] for the "present hour" for further calculations
  // The "present hour" is calculated at path->hour + 1.
  // Elsewhere in the code it is assumed that UTC 1 uses the index path->hour =
  // 0 to represent time from 0:00 to 0:59 In this calculation UTC 1 implies
  // 1:00 to 1:59 UTC so the "present hour" is path->hour + 1. This is a
  // consequence of the routine being based on the Fortran program FTZ() which
  // of course uses indexing beginning at 1 Find the "present hour" and roll it
  // over if necessary
  now = (path->hour + 1 + 24) % 24;

  // Set the value of fL[]
  path->fl = fl[now];

  // Testing
  if (kBarfcp) {
    for (t = 0; t < 24; t++) {
      for (i = 0; i <= hops; i++) {  // 90-km penetration points
        std::printf("\nP533 MSFSL FindfL: Hop number (i) %d\n", i);
        PrintControlPointData(cp[(2 * i)][t], 2 * i, t);
        PrintControlPointData(cp[(2 * i) + 1][t], (2 * i) + 1, t);
      }
    }
  }
  // Testing

  return;
}

// WinterAnomaly() calculates the winter anomaly factor for long paths (>
// 9000 km). This function uses the Table 5 P.533-12 to find Aw for any
// latitude.
//    Values other than 60 degrees latitude are determined by interpolation.
//
//    INPUT
//      double lat - Latitude of the point of interest
//      double month - The month of interest
//
//    OUTPUT
//      return Aw the interpolated winter anomaly factor
//
//    SUBROUTINES
//      None
static double WinterAnomaly(double lat, int month) {
  int ins;  // North-South index

  // Winter-anomaly factor
  double aw[12][2] = {{0.30, 0.00},   // January
                      {0.15, 0.00},   // February
                      {0.03, 0.00},   // March
                      {0.00, 0.03},   // April
                      {0.00, 0.15},   // May
                      {0.00, 0.30},   // June
                      {0.00, 0.30},   // July
                      {0.00, 0.15},   // August
                      {0.00, 0.03},   // September
                      {0.03, 0.00},   // October
                      {0.15, 0.00},   // November
                      {0.30, 0.00}};  // December

  if (lat < 0.0) {
    ins = kSouth;
  } else {
    ins = kNorth;
  }

  lat = std::fabs(lat);  // All latitudes must be positive

  if (((lat >= 0.0) && (lat <= 30.0 * kDegToRad)) ||
      (lat >= 90.0 * kDegToRad)) {
    return (0.0);
  }
  // Interpolate with the peak winter anomaly factor at 60 degrees.
  else if (lat < 60.0 * kDegToRad) {
    return (aw[month][ins] * (lat * kRadToDeg - 30.0) / 30.0);
  } else {
    return (aw[month][ins] * (90.0 - lat * kRadToDeg) / 30.0);
  }
}

// AntennaGain08() - Determines the largest antenna gain in the range 0 to 8
//   degrees elevation. At present June 2013. There is a minimum elevation
//   angle in the long model that is fixed at 3 degrees. Per Dambolt and
//   Suessmann this routine which finds the maximum gain between
//   0 and 8 degrees should not be altered under the assumption that it is
//   improbable that the antenna gain determined by the proceedure would be
//   less than 3 degrees.
//
//   INPUT
//     PathData path
//     Antenna Ant
//     int direction
//
//   OUTPUT
//     largest antenna gain in the range 0 to 8 degrees elevation
//
//   SUBROUTINES
//     AntennaGain()
double AntennaGain08(const PathData& path, const Antenna& ant, int direction,
                     double* elevation) {
  // The structure Antenna Ant is used to tell the subroutine which antenna to
  // calculate.

  double g, gmax;
  double delta;  // Elevation angle

  int i;

  // Find the largest value of transmitting gain at the required azimuth in the
  // elevation range 0 to 8 degrees
  gmax = kTinyDb;
  for (i = 0; i < 9; i++) {
    delta = (static_cast<double>(i)) * kDegToRad;
    g = AntennaGain(path, ant, delta, direction);
    if (g > gmax) {
      gmax = g;
      *elevation = i * kDegToRad;
    }
  }

  return gmax;
}

// Testing
static void PrintControlPointData(const ControlPt& cp, int i, int j) {
  double tz, ltime;

  std::printf("**********************************************************\n");
  if (i == kRdM2) {
    std::printf(
        "*            Control Point @ R - dM/2 (Hour %d)                    "
        "*\n",
        j);
  } else if (i == kTdM2) {
    std::printf(
        "*            Control Point @ T + dM/2 (Hour %d)                    "
        "*\n",
        j);
  } else {
    std::printf(
        "*            Penetration Point - %d (Hour %d)                    *\n",
        i, j);
  }
  std::printf("**********************************************************\n");
  std::printf("\tLatitude\t=\t% 5.3lf\t(% 5.3lf)\t[%d %d %d]\n", cp.l.lat,
              cp.l.lat * kRadToDeg, Degrees(cp.l.lat * kRadToDeg),
              Minutes(cp.l.lat * kRadToDeg), Seconds(cp.l.lat * kRadToDeg));
  std::printf("\tLongitude\t=\t% 5.3lf\t(% 5.3lf)\t[%d %d %d]\n", cp.l.lng,
              cp.l.lng * kRadToDeg, Degrees(cp.l.lng * kRadToDeg),
              Minutes(cp.l.lng * kRadToDeg), Seconds(cp.l.lng * kRadToDeg));
  std::printf("\tdistance = % 5.3lf\n", cp.distance);
  std::printf("\tMagnetic dip (100 km)  = % 5.3lf (deg)\n",
              cp.dip[kHr100Km] * kRadToDeg);
  std::printf("\tGyrofrequency (100 km) = % 5.3lf (MHz)\n", cp.fh[kHr100Km]);
  std::printf("\tMagnetic dip (300 km)  = % 5.3lf (deg)\n",
              cp.dip[kHr300Km] * kRadToDeg);
  std::printf("\tGyrofrequency (300 km) = % 5.3lf (MHz)\n", cp.fh[kHr300Km]);
  std::printf("\tM(3000)F2 = % 5.3lf\n", cp.m3kf2);
  std::printf("\tfoE   = % 5.3lf (MHz)\n", cp.foe);
  std::printf("\tfoF2  = % 5.3lf (MHz)\n", cp.fof2);
  std::printf("\treflection height  = % 5.3lf (km)\n", cp.hr);
  std::printf("\tsolar zenith angle = % 5.3lf (deg)\n", cp.sun.sza * kRadToDeg);
  std::printf("\tsolar declination  = % 5.3lf (deg)\n",
              cp.sun.decl * kRadToDeg);
  std::printf("\tsolar hour angle   = % 5.3lf (deg)\n", cp.sun.ha * kRadToDeg);
  std::printf("\tequation of time   = % 5.3lf (minutes)\n", cp.sun.eot);
  // Determine the tz of the control point
  tz = static_cast<int>(cp.l.lng / (15.0 * kDegToRad));
  ltime = std::fmod(cp.sun.lsr + tz + 24, 24);
  std::printf("\tlocal sunrise      = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
              Hours(cp.sun.lsr), TimeMinutes(cp.sun.lsr), Hours(ltime),
              TimeMinutes(ltime));
  ltime = std::fmod(cp.sun.lsn + tz + 24, 24);
  std::printf("\tlocal solar noon   = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
              Hours(cp.sun.lsn), TimeMinutes(cp.sun.lsn), Hours(ltime),
              TimeMinutes(ltime));
  ltime = std::fmod(cp.sun.lss + tz + 24, 24);
  std::printf("\tlocal sunset       = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
              Hours(cp.sun.lss), TimeMinutes(cp.sun.lss), Hours(ltime),
              TimeMinutes(ltime));
  ltime = std::fmod(cp.ltime + tz + 24, 24);
  std::printf("\tlocal time         = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
              Hours(cp.ltime), TimeMinutes(cp.ltime), Hours(ltime),
              TimeMinutes(ltime));
}

// Testing

// CopyCp() Copies one control point to another for the situation where they
// can not point to the same memeory location.
//
//    INPUT
//      ControlPt thisCP - The source control point that contains the
//        information to copy
//      ControlPt thatCP - The target conntrol point that will be coppied
//        to.
//
//    OUTPUT
//      None
//
//    SUBROUTINES
//      None
static void CopyCP(const ControlPt& this_cp, ControlPt* that_cp) {
  that_cp->dip[0] = this_cp.dip[0];
  that_cp->dip[1] = this_cp.dip[1];

  that_cp->distance = this_cp.distance;

  that_cp->fh[0] = this_cp.fh[0];
  that_cp->fh[1] = this_cp.fh[1];

  that_cp->foe = this_cp.foe;
  that_cp->fof2 = this_cp.fof2;
  that_cp->hr = this_cp.hr;
  that_cp->l.lat = this_cp.l.lat;
  that_cp->l.lng = this_cp.l.lng;
  that_cp->ltime = this_cp.ltime;
  that_cp->m3kf2 = this_cp.m3kf2;

  that_cp->sun.sza = this_cp.sun.sza;
  that_cp->sun.sha = this_cp.sun.sha;
  that_cp->sun.decl = this_cp.sun.decl;
  that_cp->sun.eot = this_cp.sun.eot;
  that_cp->sun.ha = this_cp.sun.ha;
  that_cp->sun.lsn = this_cp.sun.lsn;
  that_cp->sun.lsr = this_cp.sun.lsr;
  that_cp->sun.lss = this_cp.sun.lss;

  that_cp->x = this_cp.x;

  return;
}

// Testing
static int Degrees(double coord) {  // Returns the degrees of coordinates
  return static_cast<int>(coord);
}

static int Minutes(double coord) {  // Returns the minutes of coordinates
  return std::abs(static_cast<int>((coord - static_cast<int>(coord)) * 60.0));
}

static int Seconds(double coord) {  // Returns the seconds of coordinates
  return std::abs(static_cast<int>(
      (((coord - static_cast<int>(coord)) * 60.0) -
       static_cast<int>((coord - static_cast<int>(coord)) * 60.0)) *
      60.0));
}

static int Hours(double time) { return static_cast<int>(time) % 24; }

static int TimeMinutes(double time) {
  return std::abs(static_cast<int>((time - static_cast<int>(time)) * 60.0));
}
