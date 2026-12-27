#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// MUFVariability() - Calculates the F2 and E Fprob, 50% MUF (MUF50), 90%
//   MUF (MUF90) and 10% MUF (MUF10) in accordance with P.533-12
//   Section 3.7 "The path operational MUF" and
//   Section 3.6 "Within the month probability of ionospheric propagation
//   support"
//
//   INPUT
//     PathData *path
//
//   OUTPUT
//     path->muf50 = Path basic MUF 50% of a month
//     path->muf90 = Path basic MUF 90% of a month
//     path->md_e[].MUF50 = E layer 50% of the month MUF
//     path->md_f2[].MUF50 = F2 Layer 50% of the month MUF
//     path->md_e[].MUF90 = E layer 90% of the month MUF
//     path->md_f2[].MUF90 = F2 Layer 90% of the month MUF
//     path->md_f2[].deltal = F2 layer lower decile deviation of the MUF
//     path->md_f2[].deltau = F2 layer upper decile deviation of the MUF
//     path->md_e[].deltal = E layer lower decile deviation of the MUF
//     path->md_e[].deltau = E layer lower decile deviation of the MUF
//     path->md_f2[].Fprob = F2 layer within the month probability of
//       ionospheric propagation support
//     path->md_e[].Fprob = E layer within the month probability of
//       ionospheric propagation support
//
//   SUBROUTINES
//     FindfoF2var()
void MUFVariability(PathData* path) {
  int i;       // Index
  int decile;  // Decile flag

  double emuf10, emuf90;    // Temp 10% and 90% E layer MUF
  double f2muf10, f2muf90;  // Temp 10% and 90% F2 layer MUF

  // Only do this subroutine if the path is less than or equal to 9000 km if not
  // exit
  if (path->distance > 9000) return;

  // Section 3.65 seems to imply that the basic MUF for the path and the 50% MUF
  // are the same so for this calculation set them equal
  path->muf50 = path->bmuf;

  // There potentially are 3 E layer modes and 6 F2 layer modes

  // The F2 layer modes
  for (i = 0; i < kMaxF2Mds; i++) {  // There are 6 F2 layer modes
    if (path->md_f2[i].bmuf !=
        0.0) {  // If the Basic MUF is set, non-zero, the layer exists

      // Section 3.6 P.533-12 indicates that the basic MUF and MUF(50) are the
      // same.
      path->md_f2[i].muf50 = path->md_f2[i].bmuf;

      // Determine the decile factors
      decile = kDl;  // Lower decile
      // Find the deltal in the fof2var array
      path->md_f2[i].deltal = FindfoF2var(*path, LocalTime(path->cp[kMp]),
                                          path->cp[kMp].l.lat, decile);

      decile = kDu;  // Upper decile
      // Find the deltau in the fof2var array
      path->md_f2[i].deltau = FindfoF2var(*path, LocalTime(path->cp[kMp]),
                                          path->cp[kMp].l.lat, decile);

      // Find the other MUFs
      path->md_f2[i].muf10 = path->md_f2[i].deltau * path->md_f2[i].muf50;
      path->md_f2[i].muf90 = path->md_f2[i].deltal * path->md_f2[i].muf50;

      // Now determine the probability that the mode can be supported
      if (path->frequency < path->md_f2[i].muf50) {
        path->md_f2[i].fprob = Min(
            1.3 - (0.8 /
                   (1.0 + ((1.0 - (path->frequency / path->md_f2[i].muf50)) /
                           (1.0 - path->md_f2[i].deltal)))),
            1.0);
        // printf("Eq.9  Freq=%.2f MUF50=%.2f deltal=%.2f Fprob=%.2f\n",
        // path->frequency, path->md_f2[i].MUF50, path->md_f2[i].deltal,
        // path->md_f2[i].Fprob);
      } else {  // (path->frequency >= path->md_f2[i].MUF50)
        path->md_f2[i].fprob = Max(
            (0.8 / (1.0 + (((path->frequency / path->md_f2[i].muf50) - 1.0) /
                           (path->md_f2[i].deltau - 1.0)))) -
                0.3,
            0.0);
        // printf("Eq.10 Freq=%.2f MUF50=%.2f deltau=%.2f Fprob=%.2f\n",
        // path->frequency, path->md_f2[i].MUF50, path->md_f2[i].deltau,
        // path->md_f2[i].Fprob);
      }
    }
  }

  // The following loop is the same as that for the F2 layer but the decile
  // values are fixed according to Section 3.6 The lower decile delta is 0.95
  // and the upper is 1.05/ Find the E layer MUFs
  for (i = 0; i < kMaxEmds; i++) {  // There are 6 F2 layer modes
    if (path->md_e[i].bmuf !=
        0.0) {  // If the Basic MUF is set, non-zero, the layer exists

      // Section 3.6 P.533-12 indicates that the basic MUF and MUF(50) are the
      // same.
      path->md_e[i].muf50 = path->md_e[i].bmuf;

      // deltal for E layer
      path->md_e[i].deltal = 0.95;

      // deltau for the E layer
      path->md_e[i].deltau = 1.05;

      // Find the other MUFs
      path->md_e[i].muf10 = path->md_e[i].deltau * path->md_e[i].muf50;
      path->md_e[i].muf90 = path->md_e[i].deltal * path->md_e[i].muf50;

      // Now determine the probability that the mode can be supported
      if (path->frequency < path->md_e[i].muf50) {
        path->md_e[i].fprob = Min(
            1.3 -
                (0.8 / (1.0 + ((1.0 - (path->frequency / path->md_e[i].muf50)) /
                               (1.0 - path->md_e[i].deltal)))),
            1.0);
      } else {  // (path->frequency >= path->md_f2[i].MUF50)
        path->md_e[i].fprob =
            Max((0.8 / (1.0 + (((path->frequency / path->md_e[i].muf50) - 1.0) /
                               (path->md_e[i].deltau - 1.0)))) -
                    0.3,
                0.0);
      }
    }
  }

  // Now assume that the same procedure that applies to the basic MUF does for
  // the variability MUFs As was done in the MUFBasic() determine the largest of
  // the MUF90 and MUF10 Pick the MUF extrema for the path for the E and F2
  // layer
  emuf10 = 0.0;
  emuf90 = 0.0;
  for (i = 0; i < kMaxEmds; i++) {
    if (path->md_e[i].bmuf !=
        0.0) {  // If the Basic MUF is set the layer exists
      if (path->md_e[i].muf90 > emuf90) emuf90 = path->md_e[i].muf90;
      if (path->md_e[i].muf10 > emuf10) emuf10 = path->md_e[i].muf10;
    }
  }
  f2muf10 = 0.0;
  f2muf90 = 0.0;
  for (i = 0; i < kMaxF2Mds; i++) {
    if (path->md_f2[i].bmuf !=
        0.0) {  // If the Basic MUF is set the layer exists
      if (path->md_f2[i].muf90 > f2muf90) f2muf90 = path->md_f2[i].muf90;
      if (path->md_f2[i].muf10 > f2muf10) f2muf10 = path->md_f2[i].muf10;
    }
  }

  // Determine the 90% and 10% MUF amongst all existant modes
  path->muf90 = Max(emuf90, f2muf90);  // largest 90% MUF
  path->muf10 = Max(emuf10, f2muf10);  // largest 10% MUF

  return;
}

// FindfoF2var() - Determines the variation in foF2 given the season, hour,
//   latitude ss and decile This routine uses the bilinear interpolation
//   method in ITU-R P.1144-5
//
//    INPUT
//      PathData path
//      double hour - Hour of interest
//      double lat - Latitude of interest
//      int decile - Upper or lower decile index
//
//    OUTPUT
//      return interpolated value
//
//    SUBROUTINES
//      BilinearInterpolation()
double FindfoF2var(const PathData& path, double hour, double lat, int decile) {
  double ur, ul, ll, lr;  // Neighboring values

  int lat_u, lat_l;    // lower and upper lat
  int hour_u, hour_l;  // lower and upper hour
  int ssn;             // sunspot number index

  double c;  // Fractional column
  double r;  // Fractional row

  double irc;  // Interpolated value

  lat = std::fabs(lat / (5.0 * kDegToRad));  // 5 degree increments

  // Determine the fractional column and row
  // The distance between indices is 1.0
  r = lat - static_cast<int>(lat);    // The fractional part of the row
  c = hour - static_cast<int>(hour);  // The fractional part of the column

  lat_l = static_cast<int>(std::floor(lat));
  lat_u = static_cast<int>(std::ceil(lat));

  if (lat_l < 0) {
    lat_l = 18;  // rollunder
    // The sense of the fractional row is reversed when negative so fix it
    r = 1.0 - r;
  }
  if (lat_u > 18) {
    lat_u = 0;  // rollover
  }

  hour_l = static_cast<int>(std::floor(hour));
  hour_u = static_cast<int>(std::ceil(hour));

  if (hour_l < 0) {
    hour_l = 23;  // rollunder
    // The sense of the fractional column is reversed when negative so fix it
    c = 1.0 - c;
  }

  if (hour_u > 23) {
    hour_u = 0;  // rollover hour
  }

  // Determine the sunspot number index ssn.
  if (path.ssn < 50) {
    ssn = 0;
  } else if ((50 <= path.ssn) && (path.ssn <= 100)) {
    ssn = 1;
  } else {  // path-SSN > 100
    ssn = 2;
  }

  // Find the neighbors
  ll = path.fof2var[path.season][hour_l][lat_l][ssn][decile];
  lr = path.fof2var[path.season][hour_u][lat_l][ssn][decile];
  ul = path.fof2var[path.season][hour_l][lat_u][ssn][decile];
  ur = path.fof2var[path.season][hour_u][lat_u][ssn][decile];

  irc = BilinearInterpolation(ll, lr, ul, ur, r, c);

  return irc;
}
