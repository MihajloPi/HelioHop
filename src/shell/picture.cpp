#include "picture.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "coastlines.h"
#include "sky.h"

namespace shell {
namespace {

using gui::MapResult;
using gui::Metric;
using gui::Place;

constexpr unsigned kModeColors[] = {0x9b59f0, 0x34a7f0, 0xf59b1c, 0x2f9e58};
constexpr unsigned kLand = 0x5a5f63;
constexpr unsigned kSea = 0x1f2d3a;

// Says for each row and column whether its middle is on land.
std::vector<bool> FindLand(int rows, int columns) {
  std::vector<bool> land(rows * columns, false);
  const std::int16_t* steps = gui::kLandSteps;
  for (int line = 0; line < gui::kLandCount; ++line) {
    std::vector<double> lngs;
    std::vector<double> lats;
    int lng = 0;
    int lat = 0;
    for (int i = 0; i < gui::kLandSizes[line]; ++i) {
      lng += *steps++;
      lat += *steps++;
      lngs.push_back(lng / 20.0);
      lats.push_back(lat / 20.0);
    }
    for (int row = 0; row < rows; ++row) {
      const double y = 90.0 - (row + .5) * 180.0 / rows;
      for (size_t i = 0; i < lats.size(); ++i) {
        const size_t next = (i + 1) % lats.size();
        if ((lats[i] > y) == (lats[next] > y)) continue;
        const double x = lngs[i] + (lngs[next] - lngs[i]) * (y - lats[i]) /
                                       (lats[next] - lats[i]);
        // An odd number of edges to the east is inside.
        for (int column = 0; column < columns; ++column) {
          if (-180.0 + (column + .5) * 360.0 / columns >= x) break;
          land[row * columns + column] = !land[row * columns + column];
        }
      }
    }
  }
  return land;
}

const gui::Prediction& Nearest(const MapResult& map, double lat, double lng) {
  const int row =
      static_cast<int>(std::lround((lat + 90.0) / MapResult::kStep));
  const int column =
      static_cast<int>(std::lround((lng + 180.0) / MapResult::kStep));
  return map.At(std::clamp(row, 0, MapResult::kRows - 1),
                column % MapResult::kColumns);
}

}  // namespace

unsigned LevelRgb(Metric metric, int level) {
  return metric == Metric::kModes ? kModeColors[level]
                                  : gui::PaletteColor(0, level);
}

std::string Legend(const Terminal& terminal, Metric metric) {
  std::string text;
  for (int i = 0; i < gui::MetricLevels(metric); ++i) {
    const std::string name = gui::LevelName(metric, i);
    text += terminal.colors()
                ? terminal.On(LevelRgb(metric, i), " " + name + " ")
                : (i > 0 ? "  " : "") + std::to_string(i + 1) + "=" + name;
  }
  return text;
}

std::string WorldMap(const Terminal& terminal, const MapResult& map,
                     const gui::Circuit& circuit, Metric metric, double days) {
  const int columns = std::clamp((terminal.Columns() - 1) / 12 * 12, 48, 120);
  const int rows = columns / 4;  // A character is twice as high as wide.
  const std::vector<bool> land = FindLand(rows, columns);
  std::string marks(rows * columns, ' ');
  const auto mark = [&](const Place& place, char name) {
    const int row = static_cast<int>((90.0 - place.lat) / 180.0 * rows);
    const int column = static_cast<int>((place.lng + 180.0) / 360.0 * columns);
    marks[std::clamp(row, 0, rows - 1) * columns +
          std::clamp(column, 0, columns - 1)] = name;
  };
  mark(gui::MoonPlace(days), 'M');
  mark(gui::SunPlace(days), 'S');
  mark(circuit.rx, 'R');
  mark(circuit.tx, 'T');

  std::string text;
  for (int row = 0; row < rows; ++row) {
    const double lat = 90.0 - (row + .5) * 180.0 / rows;
    std::string run;  // Neighbours with the same colour
    unsigned color = 0;
    const auto flush = [&] {
      if (!run.empty()) text += terminal.On(color, run);
      run.clear();
    };
    for (int column = 0; column < columns; ++column) {
      const double lng = -180.0 + (column + .5) * 360.0 / columns;
      const gui::Prediction& p = Nearest(map, lat, lng);
      const int level =
          p.valid ? gui::MetricLevel(metric,
                                     gui::MetricValue(metric, p, map.circuit))
                  : -1;
      const bool ground = land[row * columns + column];
      const unsigned rgb = level >= 0 ? LevelRgb(metric, level)
                           : ground   ? kLand
                                      : kSea;
      char letter = marks[row * columns + column];
      if (letter == ' ') {
        if (terminal.colors()) {
          letter = ground && level >= 0 ? ':' : ' ';
        } else {
          letter = level >= 0 ? static_cast<char>('1' + level)
                   : ground   ? '.'
                              : ' ';
        }
      }
      if (rgb != color) flush();
      color = rgb;
      run += letter;
    }
    flush();
    if (!terminal.colors()) {
      while (!text.empty() && text.back() == ' ') text.pop_back();
    }
    text += '\n';
  }
  return text;
}

}  // namespace shell
