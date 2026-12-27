#ifndef ITURHFPROP_GUI_MAP_VIEW_H_
#define ITURHFPROP_GUI_MAP_VIEW_H_

#include <memory>
#include <optional>
#include <vector>

#include "engine.h"
#include "imgui.h"
#include "metric.h"
#include "texture.h"
#include "theme.h"

namespace gui {

// The part of the map that is visible. Saved with the settings.
struct MapCamera {
  bool globe = false;
  double lat = 20.0;
  double lng = 15.0;
  double zoom = 1.0;
};

// Draws a world map with the coverage, the night and the path.
class MapView {
 public:
  struct Clicks {
    std::optional<Place> tx;
    std::optional<Place> rx;
  };

  MapView();

  // Fills a rectangle of the current window. Returns the places that the user
  // chose. `result` may be null.
  Clicks Draw(ImVec2 size, const std::shared_ptr<const MapResult>& result,
              const Circuit& circuit, int hour, Metric metric,
              const ColorSet& color_set, const Theme& theme, MapCamera* camera);

 private:
  struct Point {
    float lng, lat;
    float x, y, z;  // On a globe with radius 1
  };
  struct Line {
    std::vector<Point> points;
    float west, east, south, north;
  };
  // What the picture shows, to draw it again only after a change.
  struct Key {
    std::shared_ptr<const MapResult> result;
    int month = -1;
    int hour = -1;
    Metric metric = Metric::kReliability;
    ColorSet colors;
    const Theme* theme = nullptr;
  };
  class Projection;

  static std::vector<Line> ReadLines(const std::int16_t* steps,
                                     const std::int16_t* sizes, int count);
  void FindLand();
  void Paint(const Key& key, const Circuit& circuit);
  static void DrawLines(ImDrawList* list, const Projection& projection,
                        const std::vector<Line>& lines, ImU32 color,
                        float width);
  static void DrawPath(ImDrawList* list, const Projection& projection,
                       const std::vector<Place>& places, ImU32 color,
                       float width);

  std::vector<Line> land_;
  std::vector<Line> borders_;
  std::vector<bool> is_land_;
  Key painted_;
  bool has_picture_ = false;
  Texture picture_;
  Place menu_place_;
};

// The place where the Sun is overhead, in the middle of a month.
Place SunPlace(int month, double hour);

}  // namespace gui

#endif  // ITURHFPROP_GUI_MAP_VIEW_H_
