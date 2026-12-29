#include "choices.h"

#include <algorithm>
#include <cstdio>
#include <iterator>

namespace gui {

std::string BandName(double mhz) {
  for (const Band& band : kAmateur) {
    if (band.mhz == mhz) return band.name;
  }
  for (const Band& band : kBroadcast) {
    if (band.mhz == mhz) return std::string("BC ") + band.name;
  }
  char name[32];
  std::snprintf(name, sizeof(name), "%g MHz", mhz);
  return name;
}

bool HasOwnName(double mhz) {
  const auto same = [mhz](const Band& band) { return band.mhz == mhz; };
  return std::any_of(std::begin(kAmateur), std::end(kAmateur), same) ||
         std::any_of(std::begin(kBroadcast), std::end(kBroadcast), same);
}

}  // namespace gui
