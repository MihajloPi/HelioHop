#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// ValidatePath() - Checks the data in the path for correct input.
//
// INPUT
// PathData *path
//
// OUTPUT
// returns an integer representing the validity of the data
//
// SUBROUTINES
// None
int ValidatePath(PathData* path) {
  if ((path->year < 1900) || (path->year > 2100)) return kRtnErrYear;
  if ((path->month < 0) || (path->month > 11)) return kRtnErrMonth;
  if ((path->hour < 0) || (path->hour > 23)) return kRtnErrHour;

  // There are two conditions on the path->man_made_noise
  //  1) if path->man_made_noise is positive
  //      Then the value is either a flag or a single value > 100 and < 200
  //  2) if path->man_made_noise is negative
  //      Then the user desires to cancel the noise calculation and and value is
  //      valid
  if (path->noise_p.man_made_noise > 0.0) {
    if (((path->noise_p.man_made_noise != kCity) &&
         (path->noise_p.man_made_noise != kResidential) &&
         (path->noise_p.man_made_noise != kRural) &&
         (path->noise_p.man_made_noise != kQuietRural) &&
         (path->noise_p.man_made_noise != kQuiet) &&
         (path->noise_p.man_made_noise != kNoisy)) &&
        ((path->noise_p.man_made_noise > 6.0) &&
         (path->noise_p.man_made_noise < 100.0)) &&
        (path->noise_p.man_made_noise > 200.0))
      return kRtnErrManmadeNoise;
  }

  if (path->fof2 == nullptr) return kRtnErrNoFof2Data;
  if (path->m3kf2 == nullptr) return kRtnErrNoM3kf2Data;
  if (path->noise_p.dud == nullptr) return kRtnErrNoDudData;
  if (path->noise_p.fam == nullptr) return kRtnErrNoFamData;
  if (path->fof2var == nullptr) return kRtnErrNoFof2VarData;
  if ((1 > path->ssn) || (path->ssn > 311)) return kRtnErrSsn;
  if ((path->modulation != kDigital) && (path->modulation != kAnalog))
    return kRtnErrModulation;
  if ((1.0 > path->frequency) || path->frequency > 30.0)
    return kRtnErrFrequency;
  if ((0.005 > path->bw) || (path->bw > 3e6)) return kRtnErrBw;
  if ((-30.0 > path->txpower) || (path->txpower > 60)) return kRtnErrTxPower;
  if ((-30.0 > path->snrr) || (path->snrr > 200)) return kRtnErrSnrr;
  if ((-30.0 > path->sirr) || (path->sirr > 200)) return kRtnErrSirr;
  if ((0.0 > path->f0) || (path->f0 > 1000)) return kRtnErrF0;
  if ((0.0 > path->t0) || (path->t0 > 1000)) return kRtnErrT0;
  if ((0.0 > path->a) || (path->a > 1000)) return kRtnErrA;
  if ((0.0 > path->tw) || (path->tw > 50.0)) return kRtnErrTw;
  if ((0.0 > path->fw) || (path->fw > 1000)) return kRtnErrFw;
  if ((std::fabs(path->l_tx.lat) > kPi / 2.0) ||
      (std::fabs(path->l_tx.lng) > kPi))
    return kRtnErrLTx;
  if ((std::fabs(path->l_rx.lat) > kPi / 2.0) ||
      (std::fabs(path->l_rx.lng) > kPi))
    return kRtnErrLRx;
  if (path->a_rx.pattern == nullptr) return kRtnErrRxAntennaPattern;
  if (path->a_tx.pattern == nullptr) return kRtnErrTxAntennaPattern;
  if ((1 > path->snrxxp) || (path->snrxxp > 99)) return kRtnErrSnrxxp;

  // path data valid
  return kRtnValidDataOk;
}
