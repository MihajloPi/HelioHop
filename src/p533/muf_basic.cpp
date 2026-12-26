#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// MUFBasic() Determines the Basic MUF as described in ITU-R P.533-12
// Section 3.5 F2-layer basic MUF. and Section 3.3 E-layer basic MUF. This
// routine stores the F2 and E mode information to the path structure.
//
//    INPUT
//      PathData *path
//
//    OUTPUT
//      path->cp[kMp].hr
//      path->n0_f2
//      path->n0_e
//      path->dmax
//      path->bmuf
//      path->md_f2[].BMUF
//      path->md_e[].BMUF
//
//      via CalculateCPParameters()
//      path->cp[kTd02] - The parameters for the T + d0/2 control point are
//        determined.
//      path->cp[kRd02] - The parameters for the R - d0/2 control point are
//        determined.
//
//    SUBROUTINES
//      IncidenceAngle()
//      CalcDmax()
//      CalcF2DMUF()
//      CalcB()
//      GreatCircleDistance()
//      CalculateCPParameters()
void MUFBasic(PathData* path) {
  int n0;  // order
  int n;   // dummy

  double hr;      // Mirror reflection height
  double minele;  // Min elevation in P533 was 3 degrees in radians
  double dh;      // The hop distance
  // double dhmax; // The maximum hop distance at a 500km reflection height
  double aoi;        // Angle of incidence
  double n0f2dmuf;   // Lowest-order mode basic MUF
  double f2dmuf[2];  // There are 2 F2(d)MUF calculations for d > d sub max.
  double mn0[2];     // MUF Factor of the lowest-order mode
  double mn[2];      // MUF Factor for higher-order modes
  double fracd;      // Fractional distance
  // double psi; // The angle associated with the hop length d, d = R*psi.
  double i110;   // The incident angle for a reflection height of 110 km.
  double dmax;   // path->dmax for readability
  double delta;  // Elevation angle

  // Only do this subroutine if the path is less than or equal to 9000 km if not
  // exit
  if (path->distance > 9000) return;

  // First, determine the F2 layer Basic MUF
  // Determine the mirror reflection height ( hr ) at the midpoint.
  hr = Min(1490.0 / path->cp[kMp].m3kf2 - 176.0, 500.0);

  // Store hr to the control point but use hr in this routine for readability.
  path->cp[kMp].hr = hr;

  // The mode is just determined by geometry. I will assume that the earth is a
  // sphere. So find the lowest mode by geometry. The mirror reflection height
  // will tell you if multiple hops are necessary. Determine where the horizon
  // is. If the horizon is less than half the distance you must have multiple
  // hops. Try the other modes with a max of 6. There is a minimum elevation
  // angle is MINELEANGLE degrees for the short model(See p533.h).
  minele = kMinEleAngleShort * kDegToRad;
  // Find the hop distance to the horizon (dh)
  // The angle of incidence for the minimum elevation (minele) and mirror
  // reflection height (hr)
  aoi = IncidenceAngle(minele, hr);
  // Now solve for the arc length of the half-hop length and multiply by the
  // earth's radius. Then to find the total hop length (dh) multiply by 2.0
  dh = (kPi - aoi - ((kPi / 2.0) + minele)) * kEarthRadius * 2.0;

  // *************************** Not Used
  // ****************************************** Determine the maximum hop lenght
  // for the path if the reflection height is 500 km
  // dhmax = (PI - IncidenceAngle(minele, 500.0) - ((PI/2.0) + minele))*R0*2.0;

  // The hop distance cannot be longer than 4000 km.
  dh = Min(dh, 4000.0);

  for (n0 = 0; n0 < kMaxF2Mds; n0++) {
    if (dh >
        path->distance / (n0 + 1)) {  // Is the mirror reflection height horizon
                                      // less than the n0 hop distance?
      // At this point lowest-order mode is known – store it.
      path->n0_f2 = n0;
      break;  // You have found the lowest-order mode. Jump out of the loop.
    }
  }

  // Check to see if a low order mode exists F2 layers. If it does not skip
  // Sections 3.5.1 and 3.5.2 since they are dependenton the lowest order F2
  // mode existing
  if (path->n0_f2 != kNoLowestMode) {
    // There will be several calculations that follow that require dmax and B
    // calculated at the midpoint. Both will be calculated here for clarity. The
    // calculation of dmax is dependent on the calculation of B, Eqn (6) in
    // Section 3.5.1.1 Paths up to dmax (km) ITU-R P.533-12.
    // The dmax is determined at mid-path and then stored to the path structure.
    // The path->dmax will be used elsewhere in p533().

    // Limit dmax to 4000 km
    path->dmax = Min(CalcDmax(&path->cp[kMp]), 4000.0);

    // For readability use a local variable.
    dmax = path->dmax;

    // 3.5.1 Lowest-order mode
    if (path->distance <= path->dmax) {  // 3.5.1.1 Paths up to dmax (km)

      // For this calculation the hop distance is path->distance/(n0+1).
      // The path->dmax has already been calculated at the midpoint for the
      // remainder of these calculations.
      n0f2dmuf = CalcF2DMUF(&path->cp[kMp], path->distance / (n0 + 1.0),
                            path->dmax, CalcB(&path->cp[kMp]));

      // The lowest-order F2 mode has been determined. Load it into the path
      // structure
      path->md_f2[path->n0_f2].bmuf = n0f2dmuf;  // lowest-order mode basic MUF

      // The n0F2DMUF is the basic F2 MUF of the path.
      path->bmuf = n0f2dmuf;

      // NOTE: There will be no T + d0/2 and R - d0/2 control points for this
      // path
    } else {  // 3.5.1.2 Paths longer than dmax (km)
      // In this case we have to load two new control points at T - d sub 0/2
      // and R - d sub 0/2. To find these new locations, first determine the
      // fractional distances and then find the point on the great circle
      // between tx and rx.
      fracd =
          (1.0 /
           (2.0 *
            (n0 + 1)));  // T + d sub 0/2 as a fraction of the total path length
      GreatCirclePoint(path->l_tx, path->l_rx, &(path->cp[kTd02]),
                       path->distance, fracd);
      fracd = (1.0 - (1.0 / (2.0 * (n0 + 1))));  // R - d sub 0/2 as a fraction
                                                 // of the total path length
      GreatCirclePoint(path->l_tx, path->l_rx, &(path->cp[kRd02]),
                       path->distance, fracd);
      // All distances for the control points are relative to the tx.

      // Find foF2, M(3000)F2 and foE these control points.
      CalculateCPParameters(path, &path->cp[kTd02]);
      CalculateCPParameters(path, &path->cp[kRd02]);

      // Determine the F2 basic MUF at each control point
      // For these control points calculate the basic MUF at F2(dmax)MUF
      // Note in this case for equation (3) in P.533-12 section 3.5.1.1
      f2dmuf[0] = CalcF2DMUF(&path->cp[kTd02], path->distance / (n0 + 1.0),
                             dmax, CalcB(&path->cp[kTd02]));
      f2dmuf[1] = CalcF2DMUF(&path->cp[kRd02], path->distance / (n0 + 1.0),
                             dmax, CalcB(&path->cp[kRd02]));

      path->md_f2[n0].bmuf = Min(
          f2dmuf[0],
          f2dmuf[1]);  // Basic MUF is the lower of the two control point MUFs.

      // The path MUF is small of the two MUFs calculated at the control points
      // T + d0/2 and R - d0/2
      path->bmuf = path->md_f2[n0].bmuf;
    }

    // 3.5.2 Higher-order modes (paths up to 9 000 km)
    if (path->distance <= 9000) {
      for (n = n0 + 1; n < kMaxF2Mds; n++) {
        if (path->distance <= path->dmax) {  // 3.5.2.1 Paths up to dmax (km)
          path->md_f2[n].bmuf =
              CalcF2DMUF(&path->cp[kMp], path->distance / (n + 1.0), dmax,
                         CalcB(&path->cp[kMp]));
        } else {  // 3.5.2.2 Paths longer than dmax (km)
          // The higher-order modes calculated here imply that the lowest-order
          // mode has already set up the two new control points and the basic
          // MUF has been determined. The path->bmuf is then n0F2(D)MUF. Now
          // find the mode basic MUF as a function of F2(dmax[cp[kMp]])MUF and a
          // scaling factor. The scaling factor is
          //     Mn/Mn0 = nF2(D)MUF/n0F2(D)MUF
          //        where d is the hop length of the mode and D is the total
          //        distance.
          // Note: For this calculation dmax is allowed to exceed 4000 km

          mn0[0] =
              CalcF2DMUF(&path->cp[kTd02], path->distance / (n0 + 1.0),
                         CalcDmax(&path->cp[kTd02]), CalcB(&path->cp[kTd02]));
          mn0[1] =
              CalcF2DMUF(&path->cp[kRd02], path->distance / (n0 + 1.0),
                         CalcDmax(&path->cp[kRd02]), CalcB(&path->cp[kRd02]));

          mn[0] =
              CalcF2DMUF(&path->cp[kTd02], path->distance / (n + 1.0),
                         CalcDmax(&path->cp[kTd02]), CalcB(&path->cp[kTd02]));
          mn[1] =
              CalcF2DMUF(&path->cp[kRd02], path->distance / (n + 1.0),
                         CalcDmax(&path->cp[kRd02]), CalcB(&path->cp[kRd02]));

          path->md_f2[n].bmuf =
              path->bmuf * Min(mn[0] / mn0[0], mn[1] / mn0[1]);
        }
      }
    }
  }
  // End calculation for F2 Layer Basic MUF

  // E layer basic MUF calculation
  if (path->distance < 4000.0) {
    // Determine the lowest order E mode
    hr = 110.0;  // The mirror reflection height is 110 km for the E layer basic
                 // MUF calculation

    // Determine the elevation angle
    delta = minele;

    // The angle of incidence for the minimum elevation (minele) and mirror
    // reflection height (hr)
    aoi = IncidenceAngle(delta, hr);

    // Now solve for the arc length of the half-hop length and multiply by the
    // earth's radius. Then to find the total hop length (dh) multiply by 2.0.
    dh = (kPi - aoi - ((kPi / 2.0) + minele)) * kEarthRadius * 2.0;

    // The hop distance can't be longer than 4000 km.
    dh = Min(dh, 4000.0);

    for (n0 = 0; n0 < 3; n0++) {
      if (dh > path->distance /
                   (n0 + 1)) {  // Is the mirror reflection height horizon less
                                // than the n0 hop distance?
        path->n0_e = n0;
        break;  // You have found the lowest-order mode. Jump out of the loop.
      }
    }

    // Is there a lowest order E mode?
    if (path->n0_e != kNoLowestMode) {
      // There are three E paths.
      for (n = n0; n < kMaxEmds; n++) {
        // Save the reflection height, although for E layers it is always 110.0
        // km.
        path->md_e[n].hr = hr;
        // Find the hop length for this mode.
        dh = Min(path->distance / (n + 1), 4000.0);
        // The angle of incidence for hr = 110 km.
        // First, find the angle associated with the half-hop distance, psi.
        // psi = dh/(2.0*R0);
        // Find the elevation angle, delta.
        delta = ElevationAngle(dh, hr);
        // The incident angle i110 is
        i110 = IncidenceAngle(delta, hr);
        // The control point is the midpoint
        if (path->distance < 2000.0) {
          path->md_e[n].bmuf = path->cp[kMp].foe / std::cos(i110);
        } else if (path->distance >= 2000.0 && path->distance <= 4000.0) {
          path->md_e[n].bmuf =
              Min(path->cp[kR1k].foe, path->cp[kT1k].foe) / std::cos(i110);
        } else {                     // path->distance > 4000.0
          path->md_e[n].bmuf = 0.0;  // The basic MUF is zero past 4000 km.
          // This is redundant but to make the point set the basic E layer MUF
          // to 0.0.
        }

        // Determine the lowest-order E layer mode.
        if ((path->md_e[n].bmuf != 0.0) && (path->n0_e == kNoLowestMode)) {
          path->n0_e = n;
        }
      }
    } else {  // path->distance >= 4000.0
              // There are no E layer modes for path->distance >= 4000.0.
    }
  }
  // End calculation for the E layer Basic MUF.

  // Finally, determine the path basic MUF.
  if (path->n0_e != kNoLowestMode) {
    if (path->n0_f2 != kNoLowestMode) {  // F2 and E modes exist
      path->bmuf =
          Max(path->md_e[path->n0_e].bmuf, path->md_f2[path->n0_f2].bmuf);
    } else {  // E modes exist. F2 mode do not.
      path->bmuf = path->md_e[path->n0_e].bmuf;
    }
  } else {                               // path->n0_e == kNoLowestMode
    if (path->n0_f2 != kNoLowestMode) {  // F2 modes exist. E modes do not.
      path->bmuf = path->md_f2[path->n0_f2].bmuf;
    } else {
      // This is an error condition
      path->bmuf = kTooBig;
    }
  }

  return;
}

// The following four programs perform the calculation necessary to
// determine the F2(d)MUF from Section 3.5.1.1 Paths up to dmax (km) in
// ITU-R P.533-12. These programs execute eqn (3) thru (6). They are
// separated due to necessity. Throughout p533(), differing other procedures
// use these calculations in various ways. By separating the calculation of
// F2(d)MUF in this way, dmax and F2(D)MUF can be explicitly determined. A
// single routine complicates these calculations unnecessarily. The table
// below shows how these routines relate to each other and the targeted
// equation in P.533-12.
//
//  P.533-12 Equation   Routine         Dependencies
//    (6)             CalcB()
//    (5)             CalcDmax()      (6)
//    (4)             CalcCd()        (5)(6)
//    (3)             CalcF2DMUF()    (4)(5)(6)

// CalcDmax() Finds the dmax for the path. The dmax can be calculated to be
// greater than 4000 km. Presently, June 2013, dmax can be greater than 4000
// km for the calculation of higher order MUFs. all other locations it will
// typically be restricted to 4000 km.
//
//    INPUT
//      ControlPt *CP - Control point of interest
//
//    OUTPUT
//      returns result of Eqn (5) P.533-12 dmax
//
//    SUBROUTINES
//      CalcB()
double CalcDmax(ControlPt* cp) {
  double b;
  double dmax;

  // Now you can find B
  b = CalcB(cp);

  // Determine d sub max
  dmax = 4780.0 + (12610.0 + (2140.0 / std::pow(cp->x, 2.0)) -
                   (49720.0 / std::pow(cp->x, 4.0)) +
                   (688900.0 / std::pow(cp->x, 6.0))) *
                      ((1.0 / b) - 0.303);

  return dmax;
}

// CalcB() - Determines the intermediate values B from Eqn (6) P.533-12
//
//   INPUT
//     ControlPt *CP - Control point of interest
//
//   OUTPUT
//     returns the intermediate value B
//
//   SUBROUTINES
//     None
double CalcB(ControlPt* cp) {
  double b;

  // Determine x which is the ration of foF2 to foE at the midpoint.
  if (cp->foe != 0.0) {  // Check to see if foE exists
    cp->x = Max(cp->fof2 / cp->foe, 2.0);
  } else {  // path->cp[kMp].foE == 0.0
    cp->x = 2.0;
  }

  // Now you can find B
  b = cp->m3kf2 - 0.124 +
      (std::pow(cp->m3kf2, 2) - 4) *
          (0.0215 + 0.005 * std::sin((7.854 / cp->x) - 1.9635));

  return b;
}

// CalcCd() - Performs Eqn (4) P.533-12
//
//   INPUT
//     double d - hop distance
//     double dmax - maximum hop distance
//
//   OUTPUT
//     returns the result of Eqn (4)
//
//   SUBROUTINES
//     None
double CalcCd(double d, double dmax) {
  double z;
  double cd;

  z = 1.0 - 2.0 * d / dmax;

  cd = 0.74 - 0.591 * z - 0.424 * std::pow(z, 2) - 0.090 * std::pow(z, 3) +
       0.088 * std::pow(z, 4) + 0.181 * std::pow(z, 5) + 0.096 * std::pow(z, 6);

  return cd;
}

// CalcF2DMUF() - Determines the F2 Layer MUF from Eqn (3) P.533-12
//
//   INPUT
//     ControlPt *CP - Control point of interest
//     double distance - Hop distance
//     double dmax - Maximum hop distance
//     double B - Intermediate value B
//
//   OUTPUT
//     return the F2 layer MUF
//
//   SUBROUTINES
//     CalcCd()
double CalcF2DMUF(ControlPt* cp, double distance, double dmax, double b) {
  double d;    // Temp
  double c3k;  // Cd at 3000 km
  double cd;   // Cd at D
  double f2dmuf;

  // If the distance is less than dmax use the distance
  if (distance <= dmax) {
    d = distance;
  } else {
    d = dmax;
  }

  // ITU-R P.533-12 Eqn (4)
  cd = CalcCd(d, dmax);

  d = 3000.0;  // From ITU-R P.533-12 "C sub 3000 : value of Cd for D = 3 000
               // km"

  c3k = CalcCd(d, dmax);

  f2dmuf = (1.0 + (cd / c3k) * (b - 1.0)) * cp->fof2 +
           (cp->fh[kHr300Km] / 2.0) * (1.0 - (distance / dmax));

  return f2dmuf;
}
