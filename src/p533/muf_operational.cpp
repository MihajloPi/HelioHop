#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// MUFOperational() - Calculates the operational MUF from P.533-12 Section
//   3.7 "The path operational MUF".
//
//  INPUT
//    PathData *path
//
//  OUTPUT
//    path->md_f2[].OPMUF - Operational MUF
//    path->md_f2[i].OPMUF10 - 10% of the month Operational MUF
//    path->md_f2[i].OPMUF90 - 90% of the month Operational MUF
//    path->md_e[].OPMUF - Operational MUF
//    path->md_e[i].OPMUF10 - 10% of the month Operational MUF
//    path->md_e[i].OPMUF90 - 90% of the month Operational MUF
//    path->opmuf - Path operational MUF
//    path->opmuf10 - Path operational MUF for 10% of the month
//    path->opmuf90 - Path operational MUF for 90% of the month
//
//  SUBROUTINES
//    None
void MUFOperational(PathData* path) {
  // Initialize Table 1 ITU-R P.1240-1 "Ratio of the median operational MUF to
  // the median basic MUF for an F2-mode, Rop".
  double rop[2][3][2] = {{{1.20, 1.30}, {1.15, 1.25}, {1.10, 1.20}},
                         {{1.15, 1.25}, {1.20, 1.30}, {1.25, 1.35}}};

  double opemuf, opemuf10, opemuf90;     // E layer operational MUFs
  double opf2muf, opf2muf10, opf2muf90;  // F2 layer operational MUFa

  double since_sunrise;  // Hours since sunrise
  double day_length;     // Hours from sunrise to sunset

  int time;   // Day/night index to the Rop array
  int power;  // Power index

  int i;  // Index

  // Only do this subroutine if the path is less than or equal to 9000 km if not
  // exit
  if (path->distance > 9000) return;

  // Determine if the time of interest is night or day. The sunrise, sunset and
  // time are all in UTC and rolled over to 0 - 24 hours, so sunset can come
  // before sunrise. Compare the hours since sunrise with the length of the day.
  since_sunrise =
      std::fmod(path->cp[kMp].ltime - path->cp[kMp].sun.lsr + 24.0, 24.0);
  day_length =
      std::fmod(path->cp[kMp].sun.lss - path->cp[kMp].sun.lsr + 24.0, 24.0);
  if (since_sunrise < day_length) {
    time = kDay;
  } else {  // Night
    time = kNight;
  }

  // Determine the EIRP index power
  if (path->eirp <= 30.0) {
    power = 0;
  } else {  // (path->eirp > 30.0)
    power = 0;
  }

  // Initialize the OPMUF extrema for the F2 Layer
  opf2muf = 0.0;
  opf2muf10 = 0.0;
  opf2muf90 = 0.0;

  // 6 F2 Modes OPMUF.
  // Set the OPMUF for the ith F2 mode then determine if it are the largest for
  // all existant F2 modes
  for (i = 0; i < kMaxF2Mds; i++) {
    if (path->md_f2[i].bmuf != 0.0) {
      // The mode exists
      path->md_f2[i].opmuf =
          path->md_f2[i].muf50 * rop[power][path->season][time];
      path->md_f2[i].opmuf10 = path->md_f2[i].opmuf * path->md_f2[i].deltau;
      path->md_f2[i].opmuf90 = path->md_f2[i].opmuf * path->md_f2[i].deltal;

      // Now assume that the same procedure that applies to the basic MUF and
      // variability MUF applies to the Operation MUF. As was done in the
      // MUFBasic(), determine the largest of the OPMUF, OPMUF10 and OPMUF90.
      // Pick the MUF extrema for the path for the F2 layer.
      if (path->md_f2[i].opmuf > opf2muf) opf2muf = path->md_f2[i].opmuf;
      if (path->md_f2[i].opmuf90 > opf2muf90)
        opf2muf90 = path->md_f2[i].opmuf90;
      if (path->md_f2[i].opmuf10 > opf2muf10)
        opf2muf10 = path->md_f2[i].opmuf10;
    }
  }

  // Initialize the OPMUF extrema for the E Layers
  opemuf = 0.0;
  opemuf10 = 0.0;
  opemuf90 = 0.0;

  // 3 E Modes OPMUF.
  // Set the OPMUF for the ith E mode then determine if it is the largest
  // amongst all existant E modes
  for (i = 0; i < kMaxEmds; i++) {
    if (path->md_e[i].bmuf != 0.0) {
      // The mode exists
      path->md_e[i].opmuf = path->md_e[i].bmuf;
      path->md_e[i].opmuf10 = path->md_e[i].opmuf * path->md_e[i].deltau;
      path->md_e[i].opmuf90 = path->md_e[i].opmuf * path->md_e[i].deltal;

      // Now assume that the same procedure that applies to the basic MUF and
      // variability MUF applies to the Operation MUF. As was done in the
      // MUFBasic(), determine the largest of the OPMUF, OPMUF10 and OPMUF90.
      // Pick the MUF extrema for the path for the E layer.
      if (path->md_e[i].opmuf > opemuf) opemuf = path->md_e[i].opmuf;
      if (path->md_e[i].opmuf90 > opemuf90) opemuf90 = path->md_e[i].opmuf90;
      if (path->md_e[i].opmuf10 > opemuf10) opemuf10 = path->md_e[i].opmuf10;
    }
  }

  // Now find the largest OPMUF of all existant modes
  path->opmuf = Max(opemuf, opf2muf);        // largest OPMUF
  path->opmuf90 = Max(opemuf90, opf2muf90);  // largest 90% OPMUF
  path->opmuf10 = Max(opemuf10, opf2muf10);  // largest 10% OPMUF

  return;
}
