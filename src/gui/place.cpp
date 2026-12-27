#include "place.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"

namespace gui {
namespace {

std::optional<Place> ParseLocator(const std::string& text) {
  if (text.size() != 4 && text.size() != 6 && text.size() != 8) return {};
  // Two letters, two digits, two letters, two digits.
  int value[8] = {};
  for (size_t i = 0; i < text.size(); ++i) {
    const char c =
        static_cast<char>(std::toupper(static_cast<unsigned char>(text[i])));
    const bool letter = i % 4 < 2;
    const int count = !letter ? 10 : i < 2 ? 18 : 24;
    value[i] = c - (letter ? 'A' : '0');
    if (value[i] < 0 || value[i] >= count) return {};
  }
  double lng = value[0] * 20.0 - 180.0 + value[2] * 2.0;
  double lat = value[1] * 10.0 - 90.0 + value[3];
  double size = 1.0;  // Degrees of latitude; a square is twice as wide.
  if (text.size() >= 6) {
    size /= 24.0;
    lng += value[4] * 2.0 * size;
    lat += value[5] * size;
  }
  if (text.size() == 8) {
    size /= 10.0;
    lng += value[6] * 2.0 * size;
    lat += value[7] * size;
  }
  return Place{lat + size / 2.0, lng + size};
}

}  // namespace

std::optional<Place> ParsePlace(const std::string& text) {
  const size_t first = text.find_first_not_of(" \t");
  if (first == std::string::npos) return {};
  const std::string trimmed =
      text.substr(first, text.find_last_not_of(" \t") - first + 1);
  if (const auto place = ParseLocator(trimmed)) return place;

  char* end = nullptr;
  Place place;
  place.lat = std::strtod(trimmed.c_str(), &end);
  if (end == trimmed.c_str()) return {};
  const char* second = end;
  while (*second == ' ' || *second == ',' || *second == ';') ++second;
  if (second == end) return {};
  place.lng = std::strtod(second, &end);
  if (end == second || *end != '\0') return {};
  // Written this way, the test also refuses "nan".
  if (!(std::fabs(place.lat) <= 90.0 && std::fabs(place.lng) <= 180.0)) {
    return {};
  }
  return place;
}

std::string ToLocator(const Place& place) {
  const double lng = std::clamp(place.lng + 180.0, 0.0, 359.9999);
  const double lat = std::clamp(place.lat + 90.0, 0.0, 179.9999);
  std::string text;
  text += static_cast<char>('A' + static_cast<int>(lng / 20.0));
  text += static_cast<char>('A' + static_cast<int>(lat / 10.0));
  text += static_cast<char>('0' + static_cast<int>(lng / 2.0) % 10);
  text += static_cast<char>('0' + static_cast<int>(lat) % 10);
  text += static_cast<char>('a' + static_cast<int>(lng * 12.0) % 24);
  text += static_cast<char>('a' + static_cast<int>(lat * 24.0) % 24);
  return text;
}

std::string FormatPlace(const Place& place) {
  char text[64];
  std::snprintf(text, sizeof(text), "%.2f %c, %.2f %c", std::fabs(place.lat),
                place.lat < 0.0 ? 'S' : 'N', std::fabs(place.lng),
                place.lng < 0.0 ? 'W' : 'E');
  return text;
}

double DistanceKm(const Place& from, const Place& to) {
  const double a = from.lat * kDegToRad;
  const double b = to.lat * kDegToRad;
  const double x = std::sin((b - a) / 2.0);
  const double y = std::sin((to.lng - from.lng) * kDegToRad / 2.0);
  const double h = x * x + std::cos(a) * std::cos(b) * y * y;
  return 2.0 * kEarthRadius * std::asin(std::min(1.0, std::sqrt(h)));
}

double BearingDegrees(const Place& from, const Place& to) {
  const double a = from.lat * kDegToRad;
  const double b = to.lat * kDegToRad;
  const double turn = (to.lng - from.lng) * kDegToRad;
  const double bearing =
      std::atan2(std::sin(turn) * std::cos(b),
                 std::cos(a) * std::sin(b) -
                     std::sin(a) * std::cos(b) * std::cos(turn)) *
      kRadToDeg;
  return std::fmod(bearing + 360.0, 360.0);
}

Place Travel(const Place& from, double bearing, double km) {
  const double a = from.lat * kDegToRad;
  const double b = bearing * kDegToRad;
  const double c = km / kEarthRadius;
  const double sine = std::clamp(
      std::sin(a) * std::cos(c) + std::cos(a) * std::sin(c) * std::cos(b), -1.0,
      1.0);
  const double turn = std::atan2(std::sin(b) * std::sin(c) * std::cos(a),
                                 std::cos(c) - std::sin(a) * sine);
  return {std::asin(sine) * kRadToDeg,
          std::fmod(from.lng + turn * kRadToDeg + 540.0, 360.0) - 180.0};
}

}  // namespace gui
