#ifndef ITURHFPROP_GUI_IONOSPHERE_H_
#define ITURHFPROP_GUI_IONOSPHERE_H_

#include <optional>
#include <string>
#include <vector>

#include "p533.h"
#include "place.h"

namespace gui {

// The layers of the ionosphere above one place.
struct Layers {
  double foe = 0.0;   // Critical frequencies, MHz
  double fof1 = 0.0;  // 0 if there is no F1 layer
  double fof2 = 0.0;
  double hmf2 = 0.0;    // Height of the F2 peak, km
  double gyro = 0.0;    // Gyrofrequency at 300 km, MHz
  double zenith = 0.0;  // Angle between the Sun and the vertical, degrees
};

// foE, foF2 and M(3000)F2 come from the control point of P.533.
Layers MakeLayers(const ControlPt& point, const Place& place, int ssn);

// One ray, as seen from the side.
struct Ray {
  struct Point {
    float km;  // Along the ground
    float height;
  };
  struct Landing {
    double km;
    double apex;  // The greatest height of the hop before it, km
  };
  std::vector<Point> points;
  std::vector<Landing> landings;
  bool escaped = false;  // It has left through the top.
};

// A ray that arrives at the end of the slice.
struct Arrival {
  std::string name;  // The hops, for example, 2F2 or 1E 1F2
  double elevation = 0.0;
  Ray ray;
};

// A slice through the ionosphere along a great circle. The plasma frequency
// bends the rays. The magnetic field of the Earth only counts as in the MUF of
// P.533: it adds up to half the gyrofrequency on short hops. A small correction
// gives the rays the same MUF as P.533.
class Ionosphere {
 public:
  static constexpr double kTop = 600.0;  // km
  static constexpr double kHeightStep = 2.0;
  static constexpr double kLowestAngle = 1.0;  // Degrees

  // `columns` are at equal distances from 0 to `km`. At least two.
  Ionosphere(double km, const std::vector<Layers>& columns);

  double km() const { return km_; }
  // The layers of the nearest column
  const Layers& At(double km) const;
  // The layers between the columns
  Layers Between(double km) const;
  // The plasma frequency, MHz
  double PlasmaFrequency(double km, double height) const;

  // Follows a ray until `range` km. `elevation` is in degrees.
  Ray Trace(double mhz, double elevation, double range, bool keep_points,
            double step = 2.0) const;

  // Finds the rays that arrive at the end. `skip` becomes the distance of the
  // nearest landing, or nothing if no ray comes back.
  std::vector<Arrival> FindArrivals(double mhz,
                                    std::optional<double>* skip) const;

 private:
  struct Cell {
    float squared;  // Square of the plasma frequency
    float up;       // Its change for each km upwards and along the ground
    float along;
  };
  Cell Between(double km, double height) const;

  double km_;
  double column_km_;
  int rows_;
  std::vector<Layers> columns_;
  std::vector<Cell> cells_;  // By column, then by height
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_IONOSPHERE_H_
