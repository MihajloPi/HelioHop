#ifndef ITURHFPROP_GUI_CHOICES_H_
#define ITURHFPROP_GUI_CHOICES_H_

#include <string>

#include "antennas.h"
#include "noise.h"

namespace gui {

struct Band {
  const char* name;
  double mhz;
};
inline constexpr Band kAmateur[] = {
    {"160 m", 1.85}, {"80 m", 3.7},  {"60 m", 5.36},  {"40 m", 7.1},
    {"30 m", 10.12}, {"20 m", 14.2}, {"17 m", 18.13}, {"15 m", 21.25},
    {"12 m", 24.95}, {"10 m", 28.5}};
inline constexpr Band kBroadcast[] = {
    {"120 m", 2.4},  {"90 m", 3.3},   {"75 m", 3.975}, {"60 m", 4.9},
    {"49 m", 6.05},  {"41 m", 7.325}, {"31 m", 9.65},  {"25 m", 11.85},
    {"22 m", 13.72}, {"19 m", 15.45}, {"16 m", 17.69}, {"15 m", 18.96},
    {"13 m", 21.65}, {"11 m", 25.88}};

struct SignalMode {
  const char* name;
  double bandwidth;  // Hz
  double snr;        // dB in that bandwidth
};
inline constexpr SignalMode kSignalModes[] = {{"SSB", 2700, 10},
                                              {"CW", 500, -3},
                                              {"RTTY", 500, 2},
                                              {"FT8", 2500, -20},
                                              {"AM broadcast", 9000, 20}};

struct Noise {
  const char* name;
  double value;
};
inline constexpr Noise kNoises[] = {
    {"City", kCity},   {"Residential", kResidential},
    {"Rural", kRural}, {"Quiet rural", kQuietRural},
    {"Quiet", kQuiet}, {"Noisy", kNoisy}};

inline constexpr const char* kAntennaNames[kAntennaKinds] = {
    "Dipole", "3-element Yagi (dipole below 14 MHz)", "Quarter-wave vertical",
    "Isotropic, 0 dBi", "Type 13 file"};

// For example 20 m, BC 31 m or 14.074 MHz
std::string BandName(double mhz);
// Says if the frequency is one of the bands above.
bool HasOwnName(double mhz);

}  // namespace gui

#endif  // ITURHFPROP_GUI_CHOICES_H_
