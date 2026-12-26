#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

static double MirrorReflectionHeight(const PathData& path, const ControlPt& cp,
                                     double dh);

// ELayerScreeningFrequency() Calculates the E-Layer screening frequency for
// the F2 modes from Section 4 E-layer maximum screening frequency (fs)
// ITU-R P533-11.
//
//   INPUT
//     PathData *path
//
//   OUTPUT
//     path->md_f2[k].hr - Reflection height
//     path->md_f2[k].fs - E layer screening frequency
//
//   SUBROUTINES
//     MirrorReflectionHeight()
//     ElevationAngle()
//     IncidentAngle()
void ELayerScreeningFrequency(PathData* path) {
  double dh;      // Hop distance
  double deltaf;  // Elevation angle calculated for F2 layer
  double foe;     // Critical frequency E layer
  double i;       // Angle of incidence

  int k;  // Temp

  // E layer screening is restricted to paths no longer than 4000 km.
  if (path->distance > 4000) return;

  // Determine the foE for this calculation.
  if (path->distance <= 2000.0) {
    foe = path->cp[kMp].foe;
  } else {
    foe = Max(path->cp[kT1k].foe, path->cp[kR1k].foe);
  }

  // Now find the E-Layer screening for the F2 modes that exist.
  // The hop of the F2 mode is related to the index i. Since i is an C index use
  // the hop number n = k + 1;
  for (k = path->n0_f2; k < kMaxF2Mds; k++) {
    // Determine the hop distance
    dh = path->distance / (k + 1);

    if (path->distance <= path->dmax) {
      path->md_f2[k].hr = MirrorReflectionHeight(*path, path->cp[kMp], dh);

    } else if (path->distance > path->dmax) {
      // In this case you have to find the mirror reflection height at all the
      // control points and take the mean. Assume that the hop distance is
      // path->dmax.
      path->md_f2[k].hr = (MirrorReflectionHeight(*path, path->cp[kTd02], dh) +
                           MirrorReflectionHeight(*path, path->cp[kMp], dh) +
                           MirrorReflectionHeight(*path, path->cp[kRd02], dh)) /
                          3.0;
    }

    // Find the elevation angle from equation 13 Section 5.1 Elevation angle.
    // ITU-R P.533-12
    deltaf = ElevationAngle(dh, path->md_f2[k].hr);

    // angle of incidence at height hr = 110 km
    i = IncidenceAngle(deltaf, 110.0);

    // Now calculate the E layer screening frequency.
    if (path->distance <= 2000) {
      path->md_f2[k].fs = (1.05 * foe) / std::cos(i);
    } else {  // (path->distance > 2000)
      // Use the larger of the foE at the control points 1000 km from either
      // end.
      path->md_f2[k].fs = (1.05 * foe) / std::cos(i);
    }
  }  // End for(k=path->n0_f2; k<MAXF2MODES; k++)

  return;
}

// MirrorReflectionHeight() - Calculates the mirror reflection height by the
//   method in ITU-R P.533-12 Section 5.1 "Elevation angle".
//
//   INPUT
//     PathData path
//     ControlPt CP - The control point of interest
//     double d - The hop length
//
//   OUTPUT
//     returns the mirror reflection height
//
//   SUBROUTINES
//     None
static double MirrorReflectionHeight(const PathData& path, const ControlPt& cp,
                                     double d) {
  // Initialise to prevent - warning C4701: potentially uninitialized local
  // variable 'hr' used
  double hr = 0;  // Mirror reflection height

  // Temps
  double a, b, h, x, xr, y;
  double h_ratio, z, j, u, g;
  double a1, a2, b1, b2, e1, e2, f1, f2;
  double delta_m;
  double ds, df;

  // Determine the critical frequency ratio
  x = cp.fof2 / cp.foe;

  y = Max(x, 1.8);

  delta_m =
      (0.18 / (y - 1.4)) + (0.096 * (Min(path.ssn, 160) - 25.0) / (150.0));

  xr = path.frequency / cp.fof2;

  h_ratio = (1490.0 / (cp.m3kf2 + delta_m)) - 316.0;

  if ((x > 3.33) && (xr >= 1.0)) {  // a)
    e1 = -0.09707 * std::pow(xr, 3) + 0.6870 * xr * xr - 0.7506 * xr + 0.6;

    if (xr <= 1.71) {
      f1 = -1.862 * std::pow(xr, 4) + 12.95 * std::pow(xr, 3) -
           32.03 * xr * xr + 33.50 * xr - 10.91;
    } else {  // (xr > 1.71)
      f1 = 1.21 + 0.2 * xr;
    }

    if (xr <= 3.7) {
      g = -2.102 * std::pow(xr, 4) + 19.50 * std::pow(xr, 3) - 63.15 * xr * xr -
          44.73;
    } else {
      g = 19.25;
    }

    ds = 160.0 + (h_ratio + 43.0) * g;
    a = (d - ds) / (h_ratio + 140.0);
    a1 = 140.0 + (h_ratio - 47.0) * e1;
    b1 = 150.0 + (h_ratio - 17.0) * f1 - a1;

    if ((b1 >= 0.0) && (a >= 0.0)) {
      h = a1 + b1 * std::pow(2.4, -a);
    } else {
      h = a1 + b1;
    }

    hr = Min(h, 800.0);
  } else if ((x > 3.33) && (xr < 1.0)) {  // b)
    z = Max(xr, 0.1);
    e2 = 0.1906 * z * z + 0.00583 * z + 0.1936;
    a2 = 151.0 + (h_ratio - 47.0) * e2;
    f2 = 0.645 * z * z + 0.883 * z + 0.162;
    b2 = 141.0 + (h_ratio - 24.0) * f2 - a2;
    df = Min(0.115 * d / (z * (h_ratio + 140.0)), 0.65);
    b = -7.535 * std::pow(df, 4) + 15.75 * std::pow(df, 3) - 8.834 * df * df -
        0.378 * df + 1.0;

    if (b2 >= 0.0) {
      h = a2 + b2 * b;
    } else {
      h = a2 + b2;
    }

    hr = Min(h, 800.0);

  } else if (x <= 3.33) {  // c

    j = -0.7126 * std::pow(y, 3) + 5.863 * y * y - 16.13 * y + 16.07;
    u = 8.0E-5 * (h_ratio - 80.0) * (1.0 + 11.0 * std::pow(y, -2.2)) +
        1.2E-3 * h_ratio * std::pow(y, -3.6);
    hr = Min((115.0 + h_ratio * j + u * d), 800.0);
  }

  return hr;
}

// ElevationAngle() - Determines the elevation angle from P.533-12 equation
//   (13) Section 5.1 Elevation angle given the hop distance (dh) and the
//   mirror reflection height (hr)
//
//   INPUT
//     double dh - Hop distance
//     double hr - Reflection height
//
//   OUTPUT
//     returns the elevation angle
//
//   SUBROUTINES
//     None
double ElevationAngle(double dh, double hr) {
  double ele;

  ele = ((1.0 / std::tan(dh / (2.0 * kEarthRadius))) -
         ((kEarthRadius / (kEarthRadius + hr)) /
          std::sin((dh / (2.0 * kEarthRadius)))));
  ele = std::atan(ele);

  return ele;
}

// IncidenceAngle() Determine the angle of incidence from P.533-12 equation
// (12). Section 4 E-layer maximum screening frequency (fs) given the
//   mirror reflection height (hr) and the elevation angle (deltaf)
//
//   INPUT
//     double deltaf - Elevation angle
//     double hr - Reflection height
//
//   OUTPUT
//     returns the incidence angle
//
//   SUBROUTINES
//     None
double IncidenceAngle(double deltaf, double hr) {
  return std::asin(kEarthRadius * std::cos(deltaf) / (kEarthRadius + hr));
}
