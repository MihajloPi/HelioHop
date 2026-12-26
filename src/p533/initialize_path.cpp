#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "p533.h"

static int WhatSeason(Location l, int month);
static void InitializeCPs(PathData* path);
static void InitializeModes(Mode* m, int n);

// This set of routines initializes the PathData structure
void InitializePath(PathData* path) {
  // InitializePath() - Sets the path structure output values to default
  //   values
  //
  //   INPUT
  //     PathData *path
  //
  //   OUTPUT
  //     PathData *path
  //
  //   SUBROUTINES
  //     IntializeModes()
  //     GreatCircleDistance()
  //     InitializCPs()
  //     WhatSeason()

  // It is assumed that ValidatePath() has run by this point to assure that the
  // input data is correct.

  //
  // First, zero out all variables that can potentially have values in any
  // part of this program.
  //

  // Initialize the path to be set elsewhere.

  // Clear the variables that will be determined elsewhere.
  path->b = 99.9;
  path->bcr = 0.0;
  path->bmuf = 99.9;
  path->dm_idx = kNoDominantMode;
  path->dm_ptr = nullptr;
  path->dl_si = kTinyDb;
  path->dl_sn = kTinyDb;
  path->du_si = kTinyDb;
  path->du_sn = kTinyDb;
  path->eirp = kTinyDb;
  path->ei = kTinyDb;
  path->el = kTinyDb;
  path->e0 = kTinyDb;
  path->ep = kTinyDb;
  path->es = kTinyDb;
  path->f = kTinyDb;
  path->fh = 0.0;
  path->gap = kTinyDb;
  path->grw = kTinyDb;
  path->gtl = kTinyDb;
  path->k[0] = 0.0;
  path->k[1] = 0.0;
  path->ly = 0.0;
  path->mir = kTinyDb;
  path->muf10 = 99.9;
  path->muf50 = 99.9;
  path->muf90 = 99.9;
  path->ocr = 0.0;
  path->ocrs = 0.0;
  path->opmuf = 99.9;
  path->opmuf10 = 99.9;
  path->opmuf90 = 99.9;
  path->pr = kTinyDb;
  path->rf = 0.0;
  path->rsn = 0.0;
  path->rt = 0.0;
  path->sir = kTinyDb;
  path->snr = kTinyDb;
  path->snrxx = kTinyDb;
  path->distance = 999999.9;
  path->dmax = 999999.9;
  path->ele = 2.0 * kPi;
  path->fl = 0.0;
  path->fm = 0.0;
  path->n0_e = kNoLowestMode;
  path->n0_f2 = kNoLowestMode;
  path->probocc = 0.0;
  path->ptick = 0.0;
  path->season = 99;

  // Initialize all the data in the structures.

  // Initializing modes

  InitializeModes(&path->md_f2[0], kMaxF2Mds);
  InitializeModes(&path->md_e[0], kMaxEmds);

  // End initializing modes

  // To initialize the control point, the distance between the tx and rx needs
  // to be determined. Find the great circle distance between the tx and rx.
  path->distance = GreatCircleDistance(path->l_tx, path->l_rx);

  // There is a degenerate case where path distance is zero.
  // If the distance is zero set it to epsilon as an approximation
  if (path->distance == 0.0) {
    path->distance = DBL_EPSILON;
  }

  // Determine if this is a long path. If so, adjust the distance.
  if (path->sorl == kLongPath) {
    path->distance = kEarthRadius * kPi * 2 - path->distance;
  }

  // Initialize the control points
  InitializeCPs(path);
  // End initializing control points

  // Initialize Noise from the P372 library
  InitializeNoise(&path->noise_p);
  // End Initialize Noise

  // Initialize the path variables.
  // For several calculations you need to know the season.
  path->season = WhatSeason(path->cp[kMp].l, path->month);

  return;
}

// InitializeCPs(). This routine zeros the five potential control points.
// The locations of the T - d0/2 and R - d0/2 control points are determined
// elsewhere because they are dependent on n0 ( the lowest-order F2 mode)
// The locations, distances of and ionoshpheric properties for the midpoint
// (MP) and the 1000 km away control points (T + 1000 and
//  R - 1000) are initialized here. The other control points at T + d0/2 and
//    R - d0/2 require that the lowest-order propagating mode be determined.
//    This calculation for the lowest-order propagating mode is performed in
//    MUFBasic(). Although all of these control points may not be used for
//    any given calculation, all the control points are initialized here.
//    The indices for each are shown below. The name is to aid readability.
//    The index names are given as constants and can be found in the header
//    file p533.h.
//
//    Control Point
//    Location        Index       Name
//    T + 1000          0          T1k
//    T + d0/2          1          Td02
//    M                 2          M
//    R - d0/2          3          Rd02
//    R - 1000          4          R1k
//    where T is the location (lat and long) of the transmitter
//       R is the location (lat and long) of the receiver
//       M is the location (lat and long) of the midpoint
//       d0 is the hope distance (km) of the lowest-order mode
//
//  INPUT
//    PathData *path
//
//  OTUPUT
//    initialized control points path->cp[n]
//
//  SUBROUTINES
//    GreatCirclePoint()
//    CalculateCPParameters()
static void InitializeCPs(PathData* path) {
  int i;

  double fracd;  // fractional distance

  // Initialize five control points
  for (i = 0; i < 5; i++) {
    path->cp[i].l.lat = 0.0;
    path->cp[i].l.lng = 0.0;
    path->cp[i].distance = 0.0;
    path->cp[i].foe = 0.0;
    path->cp[i].fof2 = 0.0;
    path->cp[i].m3kf2 = 0.0;
    path->cp[i].fh[kHr300Km] = 0.0;
    path->cp[i].dip[kHr300Km] = 0.0;
    path->cp[i].fh[kHr100Km] = 0.0;
    path->cp[i].dip[kHr100Km] = 0.0;
    path->cp[i].sun.lsn = 0.0;
    path->cp[i].sun.lsr = 0.0;
    path->cp[i].sun.lss = 0.0;
    path->cp[i].sun.sza = 0.0;
    path->cp[i].sun.decl = 0.0;
    path->cp[i].sun.eot = 0.0;
    path->cp[i].sun.sha = 0.0;
    path->cp[i].sun.ha = 0.0;
    path->cp[i].ltime = 0.0;
    path->cp[i].hr = 0.0;
    path->cp[i].x = 0.0;
  }

  //
  // Now calculate everything that can be before p533() begins.
  //

  // Now find MP, T1k and R1k control points.
  // First, determine the fractional distances then find the point on the great
  // circle between tx and rx. All distances for the control points are relative
  // to the tx.

  // Mid-point control point M
  // MP control point which is always used in the calculation of p533()
  fracd = 0.5;
  GreatCirclePoint(path->l_tx, path->l_rx, &path->cp[kMp], path->distance,
                   fracd);

  // Find foF2, M(3000)F2 and foE the MP control point
  CalculateCPParameters(path, &path->cp[kMp]);

  // The next two control points depend on the total path length. If the path is
  // not at least 2000 km then there is no point in determining control points
  // 1000 km from each end.
  if (path->distance >= 2000.0) {
    // R1k Control point - Fractional distance R - 1000
    fracd = (path->distance - 1000) / path->distance;
    GreatCirclePoint(path->l_tx, path->l_rx, &path->cp[kR1k], path->distance,
                     fracd);

    // T1k Control point - Fractional distance T + 1000
    fracd = 1000.0 / path->distance;
    GreatCirclePoint(path->l_tx, path->l_rx, &path->cp[kT1k], path->distance,
                     fracd);

    // Find foF2, M(3000)F2 and foE these control points
    CalculateCPParameters(path, &path->cp[kT1k]);
    CalculateCPParameters(path, &path->cp[kR1k]);
  }

  // Note the local sunrise, sunset and noon at the CPs are found when
  // IonParameters() is run.

  // The other control points at T + d0/2 and R - d0/2 require that the
  // lowest-order propagating mode be determined. This calculation is performed
  // in MUFBasic().

  return;
}

// InitializeModes() - Initialized the n number of modes: kMaxF2Mds for F2
//   and kMaxEmds for E
//
// INPUT
//   Mode *M
//   int n
//
// OUTPUT
//   n initialized modes pointed to by the base pointer *M
//
// SUBROUTINES
//   None
static void InitializeModes(Mode* m, int n) {
  int i;

  for (i = 0; i < n; i++) {
    (m + i)->bmuf = 0.0;
    (m + i)->muf90 = 0.0;
    (m + i)->muf50 = 0.0;
    (m + i)->muf10 = 0.0;
    (m + i)->opmuf = 0.0;
    (m + i)->opmuf10 = 0.0;
    (m + i)->opmuf90 = 0.0;
    (m + i)->fprob = 0.0;
    (m + i)->deltal = 0.0;
    (m + i)->deltau = 0.0;
    (m + i)->fs = 0.0;
    (m + i)->lb = -kTinyDb;
    (m + i)->ew = kTinyDb;
    (m + i)->prw = kTinyDb;
    (m + i)->grw = kTinyDb;
    (m + i)->hr = 0.0;
    (m + i)->tau = 0.0;
    (m + i)->ele = 0.0;
    (m + i)->mc = false;
  }
}

// WhatSeason() determines the month and latitude dependent index which
//   represents the season. The index is used to locate appropriate
//   variables in the fof2var array.
//
// INPUT
//   Location L
//   int month
//
// OUTPUT
//   int season
//
// SUBROUTINES
//   None
static int WhatSeason(Location l, int month) {
  // Initialise to prevent warning C4701: potentially uninitialized local
  // variable 'season' used
  int season = kWinter;

  if (l.lat >= 0) {  // Northern hemisphere and the equator
    switch (month) {
      case kNov:
      case kDec:
      case kJan:
      case kFeb:
        season = kWinter;
        break;
      case kMar:
      case kApr:
      case kSep:
      case kOct:
        season = kEquinox;
        break;
      case kMay:
      case kJun:
      case kJul:
      case kAug:
        season = kSummer;
        break;
    }
  } else {  // Southern Hemisphere
    switch (month) {
      case kMay:
      case kJun:
      case kJul:
      case kAug:
        season = kWinter;
        break;
      case kMar:
      case kApr:
      case kSep:
      case kOct:
        season = kEquinox;
        break;
      case kNov:
      case kDec:
      case kJan:
      case kFeb:
        season = kSummer;
        break;
    }
  }

  return season;
}
