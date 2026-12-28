#ifndef ITURHFPROP_GUI_ANTENNAS_H_
#define ITURHFPROP_GUI_ANTENNAS_H_

#include <memory>
#include <string>
#include <vector>

#include "ground.h"
#include "p533.h"

namespace gui {

enum class AntennaKind { kDipole, kYagi, kVertical, kIsotropic, kFile };
inline constexpr int kAntennaKinds = 5;

struct AntennaChoice {
  AntennaKind kind = AntennaKind::kDipole;
  double height = 10.0;  // Metres above the ground
  std::string file;      // A VOACAP type 13 file, for kFile
  Ground ground;         // Only for the horizontal and vertical antennas
};

inline bool operator==(const AntennaChoice& a, const AntennaChoice& b) {
  return a.kind == b.kind && a.height == b.height && a.file == b.file &&
         a.ground == b.ground;
}

// Says if the antenna has a main direction.
bool IsDirectional(AntennaKind kind);

// Says if the program calculates the pattern from the ground.
bool NeedsGround(AntennaKind kind);

// The gain in dBi over the ground, by azimuth and elevation in degrees.
// Azimuth 0 is the main direction.
class GainTable {
 public:
  static constexpr int kAzimuths = 360;
  static constexpr int kElevations = 91;

  GainTable() : gain_(kAzimuths * kElevations, 0.0) {}

  double* Row(int azimuth) { return &gain_[azimuth * kElevations]; }
  const double* Row(int azimuth) const { return &gain_[azimuth * kElevations]; }

 private:
  std::vector<double> gain_;
};

// Returns the pattern at a frequency, or null if the file can't be read.
std::shared_ptr<const GainTable> MakeGainTable(const AntennaChoice& choice,
                                               double mhz);

// Shows a gain table to P533 as an antenna with a certain bearing, without
// copying the gains.
class TurnedAntenna {
 public:
  TurnedAntenna() : rows_(GainTable::kAzimuths) {}
  TurnedAntenna(const TurnedAntenna&) = delete;
  TurnedAntenna& operator=(const TurnedAntenna&) = delete;

  // The table must outlive the use of `antenna`.
  void Turn(const GainTable& table, double bearing, Antenna* antenna);

 private:
  std::vector<double*> rows_;
  double** table_ = nullptr;
  double frequency_ = 0.0;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_ANTENNAS_H_
