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

// The azimuthal projections show the distance and the direction from the
// middle. On the equal-area one, the areas are also right.
enum class MapKind { kFlat, kGlobe, kEquidistant, kEqualArea };
inline constexpr int kMapKinds = 4;

// The part of the map that is visible. Saved with the settings.
struct MapCamera {
  MapKind kind = MapKind::kFlat;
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
    std::optional<Place> slice;  // The end of the vertical profile
  };

  MapView();

  // Fills a rectangle of the current window. Returns the places that the user
  // chose. `result` may be null. `slice` is the end of the vertical profile, if
  // that isn't the receiver. `days` is the time for the Sun and the Moon, in
  // days from the start of 1970, UTC.
  Clicks Draw(ImVec2 size, const std::shared_ptr<const MapResult>& result,
              const Circuit& circuit, const std::optional<Place>& slice,
              double days, Metric metric, const ColorSet& color_set,
              const Theme& theme, MapCamera* camera);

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
    double days = 0.0;
    Metric metric = Metric::kReliability;
    ColorSet colors;
    const Theme* theme = nullptr;
  };
  class Projection;

  static std::vector<Line> ReadLines(const std::int16_t* steps,
                                     const std::int16_t* sizes, int count);
  void FindLand();
  void Paint(const Key& key);
  static void DrawLines(ImDrawList* list, const Projection& projection,
                        const std::vector<Line>& lines, ImU32 color,
                        float width);
  // Draws the picture on a round map.
  void DrawRound(ImDrawList* list, const Projection& projection) const;
  // Draws circles of equal distance and the directions from the middle.
  static void DrawGrid(ImDrawList* list, const Projection& projection,
                       const Theme& theme);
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

}  // namespace gui

#endif  // ITURHFPROP_GUI_MAP_VIEW_H_
