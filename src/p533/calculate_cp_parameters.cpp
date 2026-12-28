#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// CalculateCPParameters() finds the ionosheric parameters foF2 and M3kF2
// for the high (SSN = 100) and low (SSN = 0), the gyrofrequency and
// magnetic dip at 100 and 300 km and the solar parameters for the control
// point. The ionospheric parameters are determined by the bi-linear
// interpolation method in P.1144-3 (2001) and linear interpolation by the
// desired SSN (Found in path->ssn - the user selected SSN) the routine
// determines the foF2 and M3F2 at the point of interest. This routine
// further determines foE at the point of interest.
//
//    INPUT
//      PathData *path
//      ControlPt *here - This is a pointer to the control point of
//        interest.
//
//    OUTPUT
//      There are four subroutines in this program that calculate the
//      parameters for the control point. Which subroutine calulates which
//      parameter is summarized below
//
//      via IonosphericParameters()
//        here->fof2 - Critical frequency of the F2 layer
//        here->m3kf2 - Critical frequency of the F2 layer for 3000 km
//      via FindFoE()
//        here->foe - Critical frequency fo the E layer
//        here->ltime - Local time
//      via Magfit()
//        here->dip[2] - Magnetic dip calculated at 100 and 300 km
//        here->fh[2] - Gyrofreqency calculated at 100 and 300 km
//      via CalculateSolarParameters()
//        here->sun.ha - Hour angle (radians)
//        here->sun.sha -  Sunrise/Sunset hour angle (radians)
//        here->sun.sza - Solar zenith angle (radians)
//        here->sun.decl - Solar declination (radians)
//        here->sun.eot- Equation of time (minutes)
//        here->sun.lsr - local sunrise (hours)
//        here->sun.lsn - local solar noon (hours)
//        here->sun.lss - local sunset (hours)
//
//    SUBROUTINES
//      IonosphericParameters()
//      CalculateSolarParameters()
//      FindfoE()
//      Magfit()
void CalculateCPParameters(PathData* path, ControlPt* here) {
  // Find the ionospheric parameters foF2 and M3kF2 at the control point here.
  // If here is not on a grid point then use bilinear interpolation.
  IonosphericParameters(here, path->fof2, path->m3kf2, path->hour, path->ssn);

  // Calculate the solar parameters.
  // These parametres are used in the MedianSkywaveFieldStrengthLong()
  // calculation. Because this routine determines the control point parameters
  // for all methods, find the solar parameters now before entering the
  // conditional loop for the foE calculation.
  // Find the solar parameters for the control point.
  // The hour index 0 is 01 UTC, as in the foF2 and M(3000)F2 maps, so add one
  // and roll over to get the UTC hour.
  CalculateSolarParameters(here, path->month,
                           static_cast<double>((path->hour + 1) % 24));

  // Calculate foE by the method outlined in P.1239-2.
  FindfoE(here, path->month, path->hour, path->ssn);

  // At each control point the gyrofrequency and magnetic dip must also be
  // calculated. The calculation is done at two heights:
  //   height = 300 km is for the determination of MUF and the long path (>
  //     9000 km).
  //   height = 100 km is used in the determination of absorption on the int
  //     paths (< 9000 km).

  MagfitBothHeights(here);

  return;
}

// IonosphericParameters() - Finds foF2 and M(3000)F2 by Bilinear
//   Interpolation.
//
//  INPUTS
//    ControlPt *here,
//    double ****foF2
//    double ****M3kF2
//    int hour
//    int SSN
//
//  OUTPUT
//    here->fof2
//    here->M3KF2
//
//  SUBROUTINES
//    BilinearInterpolation()
//
//  I am indebted to Peter Suessman for the use of his program, iongrid ver
//  1.80, which was used extensively to verify the method in this routine.
void IonosphericParameters(ControlPt* here, float**** fof2, float**** m3kf2,
                           int hour, int ssn) {
  IonosphericParametersOfHours(here, fof2, m3kf2, hour, 1, ssn);
}

void IonosphericParametersOfHours(ControlPt* here, float**** fof2,
                                  float**** m3kf2, int hour, int count,
                                  int ssn) {
  struct Neighbor {
    double fof2[2],
        m3kf2[2];    // the values for the ionospheric parameters at the point
    int j, k;        // the j (lng) and k (lat) indexes into the gridpoint map.
  } ul, ur, lr, ll;  // UL = upper left, UR = upper right, LR = lower right and
                     // LL = lower left

  struct Neighbor ned;  //

  // Temporary Varibles
  int m;  // Temp the SSN index
  int n;  // Temp hours index

  int lng, lat;  // gridmap maxima

  // For the gridpoint maps at an increment of 1.5 degrees in lat and long
  int zerolat = 60;   // The max latitude is 121
  int zerolng = 120;  // The max longitude is 241
  double
      inc;  // Increment for the gridpoint maps (1.5 * pi) / 180 = 0.0261799388
  double fracj, frack;  // Fractional "column" j and fractional "row" k

  // This routine is dependent on the 1.5 degree increment
  inc = 1.5 * kDegToRad;

  lng = 241;  // 241 Longitudes at 1.5 degree increments
  lat = 121;  // 121 lngitudes at 1.5 degree increments

  // Find the neighborhood around the point of interest
  // The neighbors are determined differently for each quadrant so that the
  // neighbors are in the correct order relative to the array indices. This is
  // done to simplify the interpolation code. There are no quadrants in the
  // foF2 and M3kF2 data array. In the foF2 and M3kF2 array the 0,0 point is
  // the southwest corner and the indicies increase north and east. First
  // determine the quadrant
  if (here->l.lat >= 0.0) {
    if (here->l.lng >= 0.0) {  // NE quad
      ll.k =
          zerolat + static_cast<int>(here->l.lat / inc);  // North is positive
      ll.j = zerolng + static_cast<int>(here->l.lng / inc);  // East is positive
      lr.k = ll.k;
      lr.j = ll.j + 1;
      ur.k = ll.k + 1;
      ur.j = ll.j + 1;
      ul.k = ll.k + 1;
      ul.j = ll.j;
      // Check the rollover conditions - corners and edges
      if (ll.j != lng - 1) {    // not on E edge
        if (ll.k != lat - 1) {  // not on N edge
                                // don't do anything
        } else {                // N edge
          // fix the N rollover - no rollover N to S
          ur.k = ll.k;
          ul.k = ll.k;
        }
      } else {                  // E edge
        if (ll.k != lat - 1) {  // not on N edge
          // fix the E rollover - rollover E to W
          lr.j = 0;
          ur.j = 0;
        } else {  // NE corner
          // Collapse to 1D
          lr.k = ll.k;
          lr.j = 0;
          ur.k = ll.k;
          ur.j = 0;
          ul.k = ll.k;
          ul.j = ll.j;
        }
      }
    } else {  // NW quad
      lr.k =
          zerolat + static_cast<int>(here->l.lat / inc);  // North is positive
      lr.j = zerolng + static_cast<int>(here->l.lng / inc);  // West is negative
      ll.k = lr.k;
      ll.j = lr.j - 1;
      ul.k = lr.k + 1;
      ul.j = lr.j - 1;
      ur.k = lr.k + 1;
      ur.j = lr.j;
      // Check the rollover conditions - corners and edges
      if (lr.j != 0.0) {        // not on W edge
        if (lr.k != lat - 1) {  // not on N edge
                                // don't do anything
        } else {                // N edge
          // fix the N rollover - no rollover N to S
          ur.k = lr.k;
          ul.k = lr.k;
        }
      } else {                  // W edge
        if (lr.k != lat - 1) {  // not on N edge
          // fix the W rollover - rollover W to E
          ll.j = lng - 1;
          ul.j = lng - 1;
        } else {  // NW corner
          // Collapse to 1D
          ll.k = lr.k;
          ll.j = lng - 1;
          ur.k = lr.k;
          ur.j = lr.j;
          ul.k = lr.k;
          ul.j = lng - 1;
        }
      }
    }
  } else {
    if (here->l.lng >= 0.0) {  // SE quad
      ul.k =
          zerolat + static_cast<int>(here->l.lat / inc);  // South is negative
      ul.j = zerolng + static_cast<int>(here->l.lng / inc);  // East is positive
      ur.k = ul.k;
      ur.j = ul.j + 1;
      ll.k = ul.k - 1;
      ll.j = ul.j;
      lr.k = ul.k - 1;
      lr.j = ul.j + 1;
      // Check the rollover conditions - corners and edges
      if (ul.j != lng - 1) {  // not on E edge
        if (ul.k != 0) {      // not on SE corner
                              // don't do anything
        } else {              // S edge
          // fix the S rollover - no rollover S to N
          ll.k = ul.k;
          lr.k = ul.k;
        }
      } else {            // E edge
        if (ul.k != 0) {  // not on SE corner
          // fix the E rollover - rollover E to W
          lr.j = 0;
          ur.j = 0;
        } else {  // SE corner
          // Collapse to 1D
          lr.k = ul.k;
          lr.j = 0;
          ur.k = ul.k;
          ur.j = 0;
          ll.k = ul.k;
          ll.j = ul.j;
        }
      }
    } else {  // SW quad
      ur.k =
          zerolat + static_cast<int>(here->l.lat / inc);  // South is negative
      ur.j = zerolng + static_cast<int>(here->l.lng / inc);  // West is negative
      ul.k = ur.k;
      ul.j = ur.j - 1;
      ll.k = ur.k - 1;
      ll.j = ur.j - 1;
      lr.k = ur.k - 1;
      lr.j = ur.j;
      // Check the rollover conditions - corners and edges
      if (ur.j != 0.0) {  // not on W edge
        if (ur.k != 0) {  // not on SW corner
                          // don't do anything
        } else {          // S edge
          // fix the N rollover - no rollover N to S
          lr.k = ur.k;
          ll.k = ur.k;
        }
      } else {            // W edge
        if (ur.k != 0) {  // not on SW corner
          // fix the W rollover - rollover W to E
          ll.j = lng - 1;
          ul.j = lng - 1;
        } else {  // SW corner
          // Collapse to 1D
          lr.k = ur.k;
          lr.j = ur.j;
          ll.k = ur.k;
          ll.j = lng - 1;
          ul.k = ur.k;
          ul.j = lng - 1;
        }
      }
    }
  }

  // Now you are ready to interpolate the value at the point of interest
  // determine the fractional "column" j and fractional "row" k for the bilinear
  // interpolation calculation
  frack = std::fabs(here->l.lat / inc) -
          static_cast<int>(
              std::fabs(here->l.lat / inc));  // Fractional row distance
  fracj = std::fabs(here->l.lng / inc) -
          static_cast<int>(
              std::fabs(here->l.lng / inc));  // Fractional column distance
  ssn = Min(ssn, kMaxSsn);

  for (n = hour; n < hour + count; n++) {
    // At this point you have the neighborhood around the point now you can
    // populate the foF2 and M3kF2 for each of the adjacent points
    for (m = 0; m < 2; m++) {  // SSN
      // Upper Left
      ul.fof2[m] = fof2[n][ul.j][ul.k][m];
      ul.m3kf2[m] = m3kf2[n][ul.j][ul.k][m];
      // Upper Right
      ur.fof2[m] = fof2[n][ur.j][ur.k][m];
      ur.m3kf2[m] = m3kf2[n][ur.j][ur.k][m];
      // Lower Left
      ll.fof2[m] = fof2[n][ll.j][ll.k][m];
      ll.m3kf2[m] = m3kf2[n][ll.j][ll.k][m];
      // Lower Right
      lr.fof2[m] = fof2[n][lr.j][lr.k][m];
      lr.m3kf2[m] = m3kf2[n][lr.j][lr.k][m];
    }

    for (m = 0; m < 2; m++) {
      ned.fof2[m] = BilinearInterpolation(ll.fof2[m], lr.fof2[m], ul.fof2[m],
                                          ur.fof2[m], frack, fracj);
      ned.m3kf2[m] = BilinearInterpolation(
          ll.m3kf2[m], lr.m3kf2[m], ul.m3kf2[m], ur.m3kf2[m], frack, fracj);
    }

    // End of calculation for foF2 and M3kF2

    // Now interpolate by the SSN. Note the SSN maximum has been restricted to a
    // maximm of 160 ITU-R P.533-12. "For most purposes it is adequate to assume
    // a linear relationship with R12 for both foF2 and M(3000)F2." ITU-R
    // P.1239-2 (10-2009)
    // Note the index on foF2 and M3kF2 in the neighbor structure is for the SSN
    // = 0 (index = 0) and SSN = 100 (index = 1)
    here[n - hour].fof2 =
        (ned.fof2[1] * ssn + ned.fof2[0] * (100.0 - ssn)) / 100.0;
    here[n - hour].m3kf2 =
        (ned.m3kf2[1] * ssn + ned.m3kf2[0] * (100.0 - ssn)) / 100.0;

    // End of calculation for foF2 and M3kF2
  }

  return;
}

// FindFoE() - Determines the critical frequency of the E-layer, foE, by the
//   method in ITU-R P.1239. This routine assumes that the solar parameters
//   have been calculated for the control point before execution.
//
//    INPUT
//      ControlPt *here
//      int month
//      int hour
//      int SSN
//
//    OUTPUT
//      here->foe critical frequency of the E-layer determined for the
//      control point here
//
//    SUBROUTINES
//      None
void FindfoE(ControlPt* here, int month, int hour, int ssn) {
  // Temps for the calculation of foE
  double a;    // solar activity factor
  double b;    // seasonal factor
  double phi;  // monthly mean 10.7 cm solar radio flux
  double m, n;

  // warning C4189: 'day15th': local variable is initialized but not referenced
  // int day15th[12] = {15,46,74,105,135,166,196,227,258,288,319,349}; // 15th
  // day of each month;

  double c;     // main latitude factor
  double x, y;  // temps
  double d;     // time-of-day factor
  double dsza;  // delta solar zenith angle
  double p, h;  // coefficients
  // End of Temporary Variables

  // Restrict the ssn to 160
  ssn = Min(ssn, kMaxSsn);

  // Now find the foE for the control point "here"
  // There are four parts to the calculation
  //   A = solar activity factor
  //   B = seasonal factor
  //   C = main latitude factor
  //   D = time-of-day factor
  // Calculation for A : solar activity factor
  // First find phi sub 12 (phi) by eqn (2) in P.1239-2 (2009)
  phi = 63.7 + 0.728 * ssn + 0.00089 * std::pow(ssn, 2);
  a = 1.0 + 0.0094 * (phi - 66.0);

  // Calculation for B : seasonal factor

  if (std::fabs(here->l.lat) < 32.0 * kDegToRad) {
    m = -1.93 + 1.92 * std::cos(here->l.lat);
  } else {  // fabs(here->l.lat) >= 32*kDegToRad
    m = 0.11 - 0.49 * std::cos(here->l.lat);
  }

  if (std::fabs(here->l.lat - here->sun.decl) < 80.0 * kDegToRad) {
    n = here->l.lat - here->sun.decl;
  } else {
    n = 80.0 * kDegToRad;
  }

  b = std::pow(std::cos(n), m);

  // Calculation for C : main latitude factor

  if (std::fabs(here->l.lat) < 32.0 * kDegToRad) {
    x = 23.0;
    y = 116.0;
  } else {  // fabs(here->l.lat) >= 32*kDegToRad
    x = 92.0;
    y = 35.0;
  }
  c = x + y * std::cos(here->l.lat);

  // Calculation of D : time-of-day factor

  // In each case in determining D from the solar zentih angle (here->sza) the p
  // exponent is determined the same
  if (std::fabs(here->l.lat) <= 12.0 * kDegToRad) {
    p = 1.31;
  } else {  // fabs(here->l.lat) > 12*kDegToRad
    p = 1.2;
  }

  // Now calculate D conditional on the solar zenith angle (here->sza)
  if (here->sun.sza <= 73.0 * kDegToRad) {
    d = std::pow(std::cos(here->sun.sza), p);
  } else if ((here->sun.sza > 73.0 * kDegToRad) &&
             (here->sun.sza < kPi / 2.0)) {  // Twilight is 90 degrees
    dsza = 6.27e-13 * std::pow((here->sun.sza * kRadToDeg - 50.0), 8.0) *
           kDegToRad;
    d = std::pow((std::cos(here->sun.sza - dsza)), p);
  } else {  // (here->sza >= 90.0*kDegToRad )
    // In this case local sunset and sunrise must be known.
    // Find h the number of hours after sunset
    hour = (hour + 1) % 24;  // Adjust time and roll over
    if ((here->sun.lss >= here->sun.lsr) && (hour >= here->sun.lss) &&
        (hour >= here->sun.lsr)) {
      h = hour - here->sun.lss;
    } else if ((here->sun.lss < here->sun.lsr) && (hour >= here->sun.lss) &&
               (hour < here->sun.lsr)) {
      h = hour - here->sun.lss;
    } else if ((here->sun.lss >= here->sun.lsr) && (hour < here->sun.lss) &&
               (hour < here->sun.lsr)) {
      h = 24.0 - here->sun.lss + hour;
    } else {
      h = 0.0;
    }

    // If it is night determine if here is in a polar region and during a period
    // of polar winter The Norwegian territory of Svalbad is known to
    // experiences a civil polar night lasting from about 11 November until 30
    // January. Civil Polar night is when the sun is 6 degrees below the
    // horizon. Because the arctic circle is at 66.5622 degrees, civil twilight
    // would be 72.5622 degrees. Although civil twilight is chosen here, the
    // precise angle of ionospheric twilight is open to debate. Half the month
    // of November to the 1st of February experiences polar night. This program
    // works on median months, so polar night will be defined as ...
    if (((here->l.lat > 72.5622 * kDegToRad) &&
         ((month == kNov) || (month == kDec) || (month == kJan))) ||
        ((here->l.lat < 72.5622 * kDegToRad) &&
         ((month == kMay) || (month == kJun) || (month == kJul)))) {
      // Northern hemisphere polar winter || Southern hemisphere polar winter
      d = std::pow(0.072, p) *
          std::exp(25.2 - 0.28 * here->sun.sza * kRadToDeg);
    } else {
      // Choose the larger of the two calculations
      d = Max((std::pow(0.072, p) * std::exp(-1.4 * h)),
              (std::pow(0.072, p) *
               std::exp(25.2 - 0.28 * here->sun.sza * kRadToDeg)));
    }
  }

  // Choose the larger of the foE calculations
  here->foe = Max(std::pow(a * b * c * d, 0.25),
                  std::pow(0.004 * std::pow((1.0 + 0.021 * phi), 2), 0.25));

  return;
}

namespace {

// What depends on the time, but not on the place
struct SunOfHour {
  double eot;   // Equation of time (minutes)
  double decl;  // Solar declination (rad)
};

SunOfHour FindSun(int month, double hour) {
  SunOfHour sun;
  double lambda;
  double epsilon;
  double nu;
  double beta;
  double a = 0.98565327;  // Average angle per day
  double b = 3.98891967;  // Minutes pre degree of Earth's rotation
  double s = std::sin(23.45 * kDegToRad);  // Earth's tile sine
  double c = std::cos(23.45 * kDegToRad);  // Earth's tile cosine
  double v = 78.746118 * kDegToRad;        // Value of nu on March 21st

  int day;
  double d;

  // The day of the year (doty) array allows us to determine the day count of
  // the day of interest
  int doty[12] = {0, 31, 59, 90, 120, 152, 181, 212, 243, 273, 304, 334};

  // At present this code only works for the 15th day of the month
  // If this changes a day field should be added to the path structure
  // and passed into this routine
  day = 15;

  d = doty[month] + day + hour / 24.0;

  // Calculate the Equation-of-Time
  // First find the time due to the elliptic orbit of the Earth
  // The average day is 360 degrees / 365.25 days a year assuming a circular
  // orbit equals 0.985653 Assume that the perihelion ( The Earth is closest to
  // the sun ) is on January 2nd. So in D days of the year the earth moves
  // through lambda degrees
  lambda = a * kDegToRad * (d - 2);

  // Determine the arc length due to an elliptical orbit
  // ( 360 degrees / PI ) * 0.016713 the shape factor of the elliptic
  // equals 1.915169
  nu = lambda + 1.915169 * kDegToRad * std::sin(lambda);

  // Find the angles associated with the tile of the Earth
  // epsilon is the mean sun angle of the Earth after N - 80 days
  epsilon = a * kDegToRad * (d - 80);

  // epsilon is +- PI/2
  if (epsilon >= 270 * kDegToRad) {
    epsilon -= 2.0 * kPi;
  } else if (epsilon >= 90 * kDegToRad) {
    epsilon -= kPi;
  }

  // The angle of the true sun is beta
  beta = std::atan(c * std::tan(epsilon));

  // Equation of Time = tilt effect + eclliptic effect
  // Where 0.398892 is the minutes per degree of Earth's rotation
  // 1440 minutes per day /361 degrees per day
  sun.eot = b * ((epsilon - beta) + (lambda - nu)) * kRadToDeg;

  // Solar declination in radians
  sun.decl =
      std::asin(s * std::sin((std::sin(a * (d - 2) * kDegToRad) * 0.016713 +
                              a * (d - 2) * kDegToRad) -
                             v));

  return sun;
}

}  // namespace

// CalculateSolarParameters() - Calculate the solar parmeters at the control
//   point for the given time and month.
//
//   INPUT
//     ControlPt *here - The control point of interest
//     int month - Month index
//     double hour - Decimal hours
//
//   OUTPUT
//     here->sun.ha - Hour angle (radians)
//     here->sun.sha -  Sunrise/Sunset hour angle (radians)
//     here->sun.sza - Solar zenith angle (radians)
//     here->sun.decl - Solar declination (radians)
//     here->sun.eot- Equation of time (minutes)
//     here->sun.lsr - local sunrise (hours)
//     here->sun.lsn - local solar noon (hours)
//     here->sun.lss - local sunset (hours)
//
//   SUBROUTINES
//     None
//
// Thanks to the following references
// See www.analemma.com/Pages/framesPage.html
// See holbert.faculty.asu.edu/eee463/SolarCalcs.pdf
// Although W is + and E is - and the time zones are also reversed
// See www.esrl.noaa.gov/gmd/grad/solcalc/solareqns.PDF
void CalculateSolarParameters(ControlPt* here, int month, double hour) {
  double cosphi;  // cosine of the solar zenith angle
  double tst;     // True solar time
  double toffset;
  double ltime;  // Local time
  double tzone;  // Time zone
  // Determine the local time, hours, minutes, seconds and time zone
  ltime =
      hour + static_cast<int>(here->l.lng / (15.0 * kDegToRad));  // Local time
  tzone = static_cast<int>(here->l.lng / (15.0 * kDegToRad));     // hours

  const SunOfHour sun = FindSun(month, hour);
  here->sun.eot = sun.eot;
  here->sun.decl = sun.decl;

  // Find the hour angle which can be found from the solar time corrected for
  // the local longitude and the eot
  toffset = (((here->l.lng / (15.0 * kDegToRad)) - tzone) * 60.0 +
             here->sun.eot);  // minutes

  tst = ltime * 60 + toffset;  // Apparent/Local/True solar time in minutes

  here->sun.ha = ((tst / 4.0) - 180) * kDegToRad;  // radians

  // Hour angle at sunrise and sunset in radians
  here->sun.sha =
      std::acos((std::cos(90.833 * (kDegToRad)) /
                 (std::cos(here->l.lat) * std::cos(here->sun.decl))) -
                (std::tan(here->l.lat) * std::tan(here->sun.decl)));

  // The cosine of the solar zenith angle can be found
  cosphi = (std::sin(here->l.lat) * std::sin(here->sun.decl)) +
           (std::cos(here->l.lat) * std::cos(here->sun.decl) *
            std::cos(here->sun.ha));

  // (watch out for the roundoff errors)
  if (std::fabs(cosphi) > 1.0) {
    if (cosphi >= 0.0)
      cosphi = 1.0;
    else
      cosphi = -1.0;
  }

  here->sun.sza =
      std::acos(cosphi);  // Solar zenith angle which will be positive even in
                          // the for southern latitudes

  // Switch the sign of the longitude for the time calculation
  // Local Sunrise relative to UTC in fractional hours
  here->sun.lsr = (720.0 + (-here->l.lng - here->sun.sha) * kRadToDeg * 4.0 -
                   here->sun.eot) /
                  60.0;

  // Local Sunset relative to UTC in fractional hours
  here->sun.lss = (720.0 + (-here->l.lng + here->sun.sha) * kRadToDeg * 4.0 -
                   here->sun.eot) /
                  60.0;

  // Local Solar noon relative to UTC in fractional hours
  here->sun.lsn =
      (720.0 + (-here->l.lng) * kRadToDeg * 4.0 - here->sun.eot) / 60.0;

  // Roll over the times. Note: add 24 because for the fmod(x, 24) x might be
  // negative
  here->sun.lsr = std::fmod(here->sun.lsr + 24.0, 24.0);
  here->sun.lss = std::fmod(here->sun.lss + 24.0, 24.0);
  here->sun.lsn = std::fmod(here->sun.lsn + 24.0, 24.0);

  // Store the UTC time to here structure
  here->ltime = hour;

  return;
}

void CalculateZenithAngles(ControlPt here[24], int month) {
  struct Trig {
    SunOfHour sun[24];
    double sin_decl[24];
    double cos_decl[24];
    int month = -1;
  };
  // These are the same for every place, so keep those of the last month.
  thread_local Trig trig;
  if (trig.month != month) {
    for (int i = 0; i < 24; ++i) {
      trig.sun[i] = FindSun(month, (i + 1) % 24);
      trig.sin_decl[i] = std::sin(trig.sun[i].decl);
      trig.cos_decl[i] = std::cos(trig.sun[i].decl);
    }
    trig.month = month;
  }
  const double sin_lat = std::sin(here[0].l.lat);
  const double cos_lat = std::cos(here[0].l.lat);
  const double zone = here[0].l.lng / (15.0 * kDegToRad);
  const int whole = static_cast<int>(zone);
  // The formulas are those of CalculateSolarParameters().
  for (int i = 0; i < 24; ++i) {
    const double hour = (i + 1) % 24;
    const double tst =
        (hour + whole) * 60 + ((zone - whole) * 60.0 + trig.sun[i].eot);
    const double ha = ((tst / 4.0) - 180) * kDegToRad;
    const double cosphi =
        sin_lat * trig.sin_decl[i] + cos_lat * trig.cos_decl[i] * std::cos(ha);
    here[i].sun.sza = std::acos(std::max(-1.0, std::min(1.0, cosphi)));
  }
}

// LocalTime() - Finds the local mean time at a control point.
//
//    INPUT
//      ControlPt cp - Control point with the UTC time and the longitude set
//
//    OUTPUT
//      returns the local mean time, 0 <= hours < 24
//
//    SUBROUTINES
//      None
double LocalTime(const ControlPt& cp) {
  return std::fmod(cp.ltime + cp.l.lng / (15.0 * kDegToRad) + 24.0, 24.0);
}

// BilinearInterpolation() - Interpolates a value given the Neighbors by
//    the method in ITU-R P.1144-5 (10/09)
//
//    INPUT
//      double LL - Lower left neighbor
//      double LR - Lower right neighbor
//      double UL - Upper left neighbor
//      double UR - Upper right neighbor
//      double r - Fraction row
//      double c - Fractional column
//
//    OUTPUT
//      returns the interpolated value
//
//    SUBROUTINES
//      None
double BilinearInterpolation(double ll, double lr, double ul, double ur,
                             double r, double c) {
  return ll * ((1.0 - r) * (1.0 - c)) + ul * ((r) * (1.0 - c)) +
         lr * ((1.0 - r) * (c)) + ur * ((r) * (c));
}
