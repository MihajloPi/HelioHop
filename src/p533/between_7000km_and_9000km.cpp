#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// Between7000kmand9000km() Interpolates between the path-distances of 7000
// and 9000 km. The interpolation method is given in ITU-R P.533-12 Section
// 5.4 "Paths between 7000 and 9000 km"
//
//  INPUT
//    PathData *path
//
//  OUTPUT
//    path-Ei - The interpolated path field strength (dB(1uV/m))
//    path->bmuf - The path basic MUF (MHz)
//
//  SUBROUTINES
//    CalcB()
//    CalcDmax()
//    CalcF2DMUF()
void Between7000kmand9000km(PathData* path) {
  double xs;       // Linear field strength of path->es
  double xl;       // Linear field strength of path->el
  double xi;       // Linear interpolated field strength
  double b;        // Intermediate value fo the MUF calculation
  double dmax;     // Maximum hop distance as calculated by Eqn (5) P.533-12
  double bmuf[2];  // Array of basic MUFs at two control points

  if ((7000.0 < path->distance) && (path->distance < 9000.0)) {
    xl = std::pow(10.0, path->el / 100.0);
    xs = std::pow(10.0, path->es / 100.0);

    xi = xs + ((path->distance - 7000.0) / 2000.0) * (xl - xs);

    path->ei = 100.0 * std::log10(xi);  // Eqn (42) P.533-12

    // Calculate the basic MUF according to P.533-12 Section 5.4 "Paths between
    // 7000 and 9000 km"
    b = CalcB(&path->cp[kTd02]);
    dmax = Min(CalcDmax(&path->cp[kTd02]), 4000.0);
    bmuf[0] = CalcF2DMUF(&path->cp[kTd02], path->distance / (path->n0_f2 + 1),
                         dmax, b);

    b = CalcB(&path->cp[kRd02]);
    dmax = Min(CalcDmax(&path->cp[kRd02]), 4000.0);
    bmuf[1] = CalcF2DMUF(&path->cp[kRd02], path->distance / (path->n0_f2 + 1),
                         dmax, b);

    path->bmuf = Min(bmuf[0], bmuf[1]);

  }  // ((7000.0 < path->distance) && (path->distance < 9000.0))

  return;
}
