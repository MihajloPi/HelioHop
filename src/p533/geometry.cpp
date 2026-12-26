#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

// GreatCircleDistance() determines the distance in km between here and
// there on the great circle.
//
//    INPUT
//      here - Control point origin of calculation
//      there - Control point terminus of calculation
//
//    OUTPUT
//      returns the distance (km) between here and there
//
//    SUBROUTINES
//      None
double GreatCircleDistance(Location here, Location there) {
  return 2.0 * kEarthRadius *
         std::asin(std::sqrt(
             std::pow((std::sin((here.lat - there.lat) / 2.0)), 2.0) +
             std::cos(here.lat) * std::cos(there.lat) *
                 std::pow((std::sin((here.lng - there.lng) / 2.0)), 2.0)));

}  //  GreatCircleDistance()

// GreatCirclePoint() determines the lat and long of a point on a great
// circle path of length distance from here to there. The point is
// determined at fraction*distance from here.
//
//   INPUT
//     here - Location origin of calculation
//     there - Location point terminus of calculation
//     distance - Distance from here to there
//     fraction - Fraction of the distance from here to there to determine
//       the mid-path
//
//   OUTPUT
//     midpnt->l.lat - Mid-point latitude
//     midpnt->l.lng - Mid-point longitude
//     midpnt->distance - Mid-point distance from here
//
//   SUBROUTINES
//     None
void GreatCirclePoint(Location here, Location there, ControlPt* midpnt,
                      double distance, double fraction) {
  double a, b, d, x, y, z;  // temp variables

  if (distance != 0.0) {
    midpnt->distance = distance * fraction;
    d = distance / kEarthRadius;
    a = std::sin((1 - fraction) * d) / std::sin(d);
    b = std::sin(fraction * d) / std::sin(d);
    x = a * std::cos(here.lat) * std::cos(here.lng) +
        b * std::cos(there.lat) * std::cos(there.lng);
    y = a * std::cos(here.lat) * std::sin(here.lng) +
        b * std::cos(there.lat) * std::sin(there.lng);
    z = a * std::sin(here.lat) + b * std::sin(there.lat);
    midpnt->l.lat = std::atan2(z, std::sqrt(std::pow(x, 2) + std::pow(y, 2)));
    midpnt->l.lng = std::atan2(y, x);
  } else if (distance == 0) {
    midpnt->distance = 0.0;
    midpnt->l.lat = here.lat;
    midpnt->l.lng = here.lng;
  }

  return;

}  // GreatCirclePoint()

// GeomagneticCoords() - Conversion from geographic coordinates to
//   geomagnetic coordinates (lat, lng)
//
//   INPUT
//     here - Location origin of calculation
//
//   OUTPUT
//     there - Location with geomagnetic location of here
//
//   SUBROUTINES
//     None
void GeomagneticCoords(Location here, Location* there) {
  Location geomag_n_pole;

  // This was the pole location when the coefficients Lh were determined.
  // In 1955 the Geomagnetic North Pole was at 78.5N  69.2W,
  //        while the South Pole was at  78.5S  110.8E
  geomag_n_pole.lat = 78.5 * kDegToRad;
  geomag_n_pole.lng = -68.2 * kDegToRad;

  there->lat = std::asin(std::sin(here.lat) * std::sin(geomag_n_pole.lat) +
                         std::cos(here.lat) * std::cos(geomag_n_pole.lat) *
                             std::cos(here.lng - geomag_n_pole.lng));
  there->lng =
      std::asin(std::cos(here.lat) * std::sin(here.lng - geomag_n_pole.lng) /
                std::cos(there->lat));

  return;
}

// Bearing() - Determines the bearing of a Location
//
//    INPUT
//      here - Location of the origin of calculation
//      there - Location of the terminus of the calculation
//      direction - Either the short or long way round
//
//    OUTPUT
//      returns the bearing from here to there
//
//    SUBROUTINES
//      None
double Bearing(Location here, Location there, int direction) {
  // N and E are positive
  // S and W are negative

  double numerator, denominator;
  double bearing;

  numerator = std::sin(there.lng - here.lng) * std::cos(there.lat);
  denominator =
      std::cos(here.lat) * std::sin(there.lat) -
      std::sin(here.lat) * std::cos(there.lat) * std::cos(there.lng - here.lng);

  bearing = std::atan2(numerator, denominator);

  bearing = std::fmod((2.0 * kPi + bearing), 2.0 * kPi);

  if (direction == kLongPath) {
    // Flip the bearing around since you are looking at the long way round
    // Then modulo 2*PI
    bearing = std::fmod((2.0 * kPi + (bearing + kPi)), 2.0 * kPi);
  }

  return bearing;
}
