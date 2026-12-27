#ifndef ITURHFPROP_GUI_PLACE_H_
#define ITURHFPROP_GUI_PLACE_H_

#include <optional>
#include <string>

namespace gui {

// A location in degrees, north and east positive.
struct Place {
  double lat = 0.0;
  double lng = 0.0;
};

inline bool operator==(const Place& a, const Place& b) {
  return a.lat == b.lat && a.lng == b.lng;
}

// Reads a Maidenhead locator (JN36, JN36bf or JN36bf12) or a latitude and
// longitude ("46.22, 6.13").
std::optional<Place> ParsePlace(const std::string& text);

// Returns the locator with six characters.
std::string ToLocator(const Place& place);

// Returns, for example, "46.22 N, 6.13 E".
std::string FormatPlace(const Place& place);

double DistanceKm(const Place& from, const Place& to);

// Returns the bearing of the short path in degrees, from 0 to 360.
double BearingDegrees(const Place& from, const Place& to);

// Returns the place at a distance along a great circle.
Place Travel(const Place& from, double bearing, double km);

}  // namespace gui

#endif  // ITURHFPROP_GUI_PLACE_H_
