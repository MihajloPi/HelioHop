#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "iturhfprop.h"
#include "p533.h"

int ValidateITURHFP(const ITURHFProp& iturhfp) {
  if ((iturhfp.tx_bearing > 2.0 * kPi) || (iturhfp.tx_bearing < 0.0))
    return kRtnErrTxBearing;
  if ((iturhfp.rx_bearing > 2.0 * kPi) || (iturhfp.rx_bearing < 0.0))
    return kRtnErrRxBearing;
  if ((iturhfp.tx_gos < kTinyDb) || (iturhfp.tx_gos > 60.0))
    return kRtnErrTxGos;
  if ((iturhfp.rx_gos < kTinyDb) || (iturhfp.rx_gos > 60.0))
    return kRtnErrRxGos;

  if ((iturhfp.l_ll.lat < -kPi / 2.0) || (iturhfp.l_ll.lat > kPi / 2.0))
    return kRtnErrLlLat;
  if ((iturhfp.l_lr.lat < -kPi / 2.0) || (iturhfp.l_lr.lat > kPi / 2.0))
    return kRtnErrLrLat;
  if ((iturhfp.l_ul.lat < -kPi / 2.0) || (iturhfp.l_ul.lat > kPi / 2.0))
    return kRtnErrUlLat;
  if ((iturhfp.l_ur.lat < -kPi / 2.0) || (iturhfp.l_ur.lat > kPi / 2.0))
    return kRtnErrUrLat;

  if ((iturhfp.l_ll.lng < -kPi) || (iturhfp.l_ll.lng > kPi))
    return kRtnErrLlLng;
  if ((iturhfp.l_lr.lng < -kPi) || (iturhfp.l_lr.lng > kPi))
    return kRtnErrLrLng;
  if ((iturhfp.l_ul.lng < -kPi) || (iturhfp.l_ul.lng > kPi))
    return kRtnErrUlLng;
  if ((iturhfp.l_ur.lng < -kPi) || (iturhfp.l_ur.lng > kPi))
    return kRtnErrUrLng;

  // Lower/upper checks
  if ((iturhfp.l_ll.lat > iturhfp.l_ul.lat) ||
      (iturhfp.l_ll.lat > iturhfp.l_ur.lat))
    return kRtnErrLl;
  if ((iturhfp.l_lr.lat > iturhfp.l_ul.lat) ||
      (iturhfp.l_lr.lat > iturhfp.l_ur.lat))
    return kRtnErrLr;
  if ((iturhfp.l_ul.lat < iturhfp.l_ll.lat) ||
      (iturhfp.l_ul.lat < iturhfp.l_lr.lat))
    return kRtnErrUl;
  if ((iturhfp.l_ur.lat < iturhfp.l_ll.lat) ||
      (iturhfp.l_ur.lat < iturhfp.l_lr.lat))
    return kRtnErrUr;

  // Left/right checks
  if ((iturhfp.l_ll.lng > iturhfp.l_lr.lng) ||
      (iturhfp.l_ll.lng > iturhfp.l_ur.lng))
    return kRtnErrLl;
  if ((iturhfp.l_lr.lng < iturhfp.l_ul.lng) ||
      (iturhfp.l_lr.lng < iturhfp.l_ll.lng))
    return kRtnErrLr;
  if ((iturhfp.l_ul.lng > iturhfp.l_lr.lng) ||
      (iturhfp.l_ul.lng > iturhfp.l_ur.lng))
    return kRtnErrUl;
  if ((iturhfp.l_ur.lng < iturhfp.l_ul.lng) ||
      (iturhfp.l_ur.lng < iturhfp.l_ll.lng))
    return kRtnErrUr;

  // Make sure the user is asking for a box.
  if (iturhfp.l_ll.lat != iturhfp.l_lr.lat) return kRtnErrLLat;
  if (iturhfp.l_ul.lat != iturhfp.l_ur.lat) return kRtnErrULat;
  if (iturhfp.l_ll.lng != iturhfp.l_ul.lng) return kRtnErrLLng;
  if (iturhfp.l_lr.lng != iturhfp.l_ur.lng) return kRtnErrRLng;

  if ((iturhfp.antenna_orientation != kManual) &&
      (iturhfp.antenna_orientation != kPointAtEachOther))
    return kRtnErrAntennaOrn;

  return kRtnValidateIturhfpOk;
}
