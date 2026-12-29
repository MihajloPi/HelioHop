#include "map_view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "coastlines.h"
#include "common.h"
#include "sky.h"

namespace gui {
namespace {

constexpr int kWidth = 1440;  // Pixels of the picture
constexpr int kHeight = 720;
constexpr double kMaxZoom = 40.0;
constexpr int kGlobeStep = 4;  // Degrees between the corners of the globe

double WrapLongitude(double lng) {
  return lng - 360.0 * std::floor((lng + 180.0) / 360.0);
}

struct Color {
  float r, g, b;
};

Color ToColor(ImU32 color) {
  return {static_cast<float>(color >> IM_COL32_R_SHIFT & 255),
          static_cast<float>(color >> IM_COL32_G_SHIFT & 255),
          static_cast<float>(color >> IM_COL32_B_SHIFT & 255)};
}

// The value between the four nearest cells. Cells without a prediction, next to
// the transmitter, don't count.
float Between(const std::vector<float>& values, double lat, double lng) {
  const double row = (lat + 90.0) / MapResult::kStep;
  const double column = (lng + 180.0) / MapResult::kStep;
  const int r = std::clamp(static_cast<int>(row), 0, MapResult::kRows - 2);
  const int c = static_cast<int>(column);
  const double y = row - r;
  const double x = column - c;
  double sum = 0.0;
  double weights = 0.0;
  for (int i = 0; i < 4; ++i) {
    const float value = values[(r + i / 2) * MapResult::kColumns +
                               (c + i % 2) % MapResult::kColumns];
    if (std::isnan(value)) continue;
    const double weight = (i / 2 ? y : 1.0 - y) * (i % 2 ? x : 1.0 - x);
    sum += weight * value;
    weights += weight;
  }
  return weights > 1e-6 ? static_cast<float>(sum / weights) : NAN;
}

std::vector<float> Values(const MapResult& result, Metric metric) {
  std::vector<float> values;
  values.reserve(result.cells.size());
  for (const Prediction& cell : result.cells) {
    values.push_back(cell.valid ? MetricValue(metric, cell, result.circuit)
                                : NAN);
  }
  return values;
}

}  // namespace

// ---- Projection
// --------------------------------------------------------------

class MapView::Projection {
 public:
  Projection(ImVec2 origin, ImVec2 size, const MapCamera& camera)
      : camera_(camera),
        size_(size),
        middle_(origin.x + size.x / 2.0f, origin.y + size.y / 2.0f),
        sin_lat_(std::sin(camera.lat * kDegToRad)),
        cos_lat_(std::cos(camera.lat * kDegToRad)),
        sin_lng_(std::sin(camera.lng * kDegToRad)),
        cos_lng_(std::cos(camera.lng * kDegToRad)) {
    const double side = std::min(size.x, size.y);
    if (flat()) {
      scale_ = camera.zoom * std::max(size.x / 360.0, size.y / 180.0);
    } else if (azimuthal()) {  // Leave room for the directions around it.
      scale_ =
          camera.zoom * std::max(20.0, side / 2.0 - ImGui::GetFontSize() * 1.7);
    } else {
      scale_ = camera.zoom * side * .48;
    }
  }

  bool flat() const { return camera_.kind == MapKind::kFlat; }
  bool azimuthal() const {
    return camera_.kind == MapKind::kEquidistant ||
           camera_.kind == MapKind::kEqualArea;
  }
  // Pixels per degree, or the radius of a round map
  double scale() const { return scale_; }
  ImVec2 middle() const { return middle_; }

  // On a round map, the part of the radius for an angle from the middle, in
  // radians, and the reverse
  double RadiusOf(double angle) const {
    switch (camera_.kind) {
      case MapKind::kEquidistant:
        return angle / kPi;
      case MapKind::kEqualArea:
        return std::sin(angle / 2.0);
      default:
        return std::sin(angle);
    }
  }
  double AngleOf(double radius) const {
    switch (camera_.kind) {
      case MapKind::kEquidistant:
        return radius * kPi;
      case MapKind::kEqualArea:
        return 2.0 * std::asin(std::min(1.0, radius));
      default:
        return std::asin(std::min(1.0, radius));
    }
  }

  // Whether a line between two points of a round map would cross the whole map,
  // because it passes the place opposite the middle.
  bool Jumps(ImVec2 a, ImVec2 b) const {
    return azimuthal() && std::hypot(a.x - b.x, a.y - b.y) > .35 * scale_;
  }

  // Returns false behind the globe. The point is then on its edge.
  bool Project(const Point& p, ImVec2* screen) const {
    if (flat()) {
      *screen = Flat(p.lng, p.lat);
      return true;
    }
    const double east = p.y * cos_lng_ - p.x * sin_lng_;
    const double front = p.x * cos_lng_ + p.y * sin_lng_;
    double x = east;
    double y = p.z * cos_lat_ - front * sin_lat_;
    const double depth = p.z * sin_lat_ + front * cos_lat_;
    if (azimuthal()) {
      const double length = std::hypot(x, y);
      const double radius = RadiusOf(std::atan2(length, depth));
      const double stretch = length > 1e-9 ? radius / length : 0.0;
      *screen = ImVec2(middle_.x + static_cast<float>(x * stretch * scale_),
                       middle_.y - static_cast<float>(y * stretch * scale_));
      return true;
    }
    if (depth < 0.0) {
      const double length = std::max(1e-9, std::hypot(x, y));
      x /= length;
      y /= length;
    }
    *screen = ImVec2(middle_.x + static_cast<float>(x * scale_),
                     middle_.y - static_cast<float>(y * scale_));
    return depth >= 0.0;
  }

  // The flat map repeats, so a longitude can be outside -180 to 180.
  ImVec2 Flat(double lng, double lat) const {
    return ImVec2(middle_.x + static_cast<float>((lng - camera_.lng) * scale_),
                  middle_.y - static_cast<float>((lat - camera_.lat) * scale_));
  }

  std::optional<Place> Unproject(ImVec2 screen) const {
    double x = (screen.x - middle_.x) / scale_;
    double y = (middle_.y - screen.y) / scale_;
    if (flat()) {
      const double lat = camera_.lat + y;
      if (std::fabs(lat) > 90.0) return {};
      return Place{lat, WrapLongitude(camera_.lng + x)};
    }
    const double radius = std::hypot(x, y);
    if (radius >= 1.0) return {};
    const double angle = AngleOf(radius);
    const double depth = std::cos(angle);
    if (radius > 1e-9) {
      x *= std::sin(angle) / radius;
      y *= std::sin(angle) / radius;
    }
    const double front = depth * cos_lat_ - y * sin_lat_;
    return Place{
        std::asin(std::clamp(y * cos_lat_ + depth * sin_lat_, -1.0, 1.0)) *
            kRadToDeg,
        WrapLongitude(camera_.lng + std::atan2(x, front) * kRadToDeg)};
  }

  // The part of the flat map that is visible, in degrees
  double west() const { return camera_.lng - size_.x / 2.0 / scale_; }
  double east() const { return camera_.lng + size_.x / 2.0 / scale_; }
  double south() const { return camera_.lat - size_.y / 2.0 / scale_; }
  double north() const { return camera_.lat + size_.y / 2.0 / scale_; }

 private:
  MapCamera camera_;
  ImVec2 size_;
  ImVec2 middle_;
  double sin_lat_, cos_lat_, sin_lng_, cos_lng_;
  double scale_;
};

namespace {

template <typename Point>
Point MakePoint(double lat, double lng) {
  const double a = lat * kDegToRad;
  const double b = lng * kDegToRad;
  return {static_cast<float>(lng), static_cast<float>(lat),
          static_cast<float>(std::cos(a) * std::cos(b)),
          static_cast<float>(std::cos(a) * std::sin(b)),
          static_cast<float>(std::sin(a))};
}

}  // namespace

// ---- MapView
// -----------------------------------------------------------------

MapView::MapView()
    : land_(ReadLines(kLandSteps, kLandSizes, kLandCount)),
      borders_(ReadLines(kBorderSteps, kBorderSizes, kBorderCount)) {
  FindLand();
}

std::vector<MapView::Line> MapView::ReadLines(const std::int16_t* steps,
                                              const std::int16_t* sizes,
                                              int count) {
  std::vector<Line> lines(count);
  for (int i = 0; i < count; ++i) {
    Line& line = lines[i];
    line.west = line.south = 1000.0f;
    line.east = line.north = -1000.0f;
    int lng = 0;
    int lat = 0;
    for (int j = 0; j < sizes[i]; ++j) {
      lng += *steps++;
      lat += *steps++;
      const Point p = MakePoint<Point>(lat / 20.0, lng / 20.0);
      line.points.push_back(p);
      line.west = std::min(line.west, p.lng);
      line.east = std::max(line.east, p.lng);
      line.south = std::min(line.south, p.lat);
      line.north = std::max(line.north, p.lat);
    }
  }
  return lines;
}

void MapView::FindLand() {
  is_land_.assign(kWidth * kHeight, false);
  std::vector<std::vector<float>> crossings(kHeight);
  for (const Line& line : land_) {
    const size_t count = line.points.size();
    for (size_t i = 0; i < count; ++i) {
      const Point& p = line.points[i];
      const Point& q = line.points[(i + 1) % count];
      // The centre of row y is at latitude 90 - (y + .5) / 4.
      const float top = (90.0f - std::max(p.lat, q.lat)) * 4.0f - .5f;
      const float bottom = (90.0f - std::min(p.lat, q.lat)) * 4.0f - .5f;
      for (int y = std::max(0, static_cast<int>(std::ceil(top)));
           y < bottom && y < kHeight; ++y) {
        const float lat = 90.0f - (y + .5f) / 4.0f;
        crossings[y].push_back(p.lng + (q.lng - p.lng) * (lat - p.lat) /
                                           (q.lat - p.lat));
      }
    }
  }
  for (int y = 0; y < kHeight; ++y) {
    std::sort(crossings[y].begin(), crossings[y].end());
    for (size_t i = 0; i + 1 < crossings[y].size(); i += 2) {
      const int from = std::max(
          0, static_cast<int>(std::ceil((crossings[y][i] + 180.0f) * 4 - .5f)));
      const int to = std::min(
          kWidth, static_cast<int>(
                      std::ceil((crossings[y][i + 1] + 180.0f) * 4 - .5f)));
      for (int x = from; x < to; ++x) is_land_[y * kWidth + x] = true;
    }
  }
}

void MapView::Paint(const Key& key) {
  const Color land = ToColor(ToColor32(key.theme->land));
  const Color sea = ToColor(ToColor32(key.theme->sea));
  std::vector<Color> colors;
  for (int i = 0; i < MetricLevels(key.metric); ++i) {
    colors.push_back(ToColor(LevelColor(key.metric, key.colors, i)));
  }
  std::vector<float> values;
  if (key.result != nullptr) values = Values(*key.result, key.metric);

  const Place sun = SunPlace(key.days);
  const float sin_sun = static_cast<float>(std::sin(sun.lat * kDegToRad));
  const float cos_sun = static_cast<float>(std::cos(sun.lat * kDegToRad));
  std::vector<float> cos_turn(kWidth);
  for (int x = 0; x < kWidth; ++x) {
    cos_turn[x] = static_cast<float>(
        std::cos(((x + .5) / 4.0 - 180.0 - sun.lng) * kDegToRad));
  }
  std::vector<ImU32> pixels(kWidth * kHeight);
  for (int y = 0; y < kHeight; ++y) {
    const double lat = 90.0 - (y + .5) / 4.0;
    const float a = static_cast<float>(std::sin(lat * kDegToRad)) * sin_sun;
    const float b = static_cast<float>(std::cos(lat * kDegToRad)) * cos_sun;
    for (int x = 0; x < kWidth; ++x) {
      // Darker through the twilight, until the Sun is 12 degrees down
      const float sine = a + b * cos_turn[x];
      const float night =
          sine < 0.0f ? std::clamp(-sine / .208f + .12f, 0.0f, 1.0f) : 0.0f;
      const float shade = 1.0f - .36f * night;
      Color c = is_land_[y * kWidth + x] ? land : sea;
      c = {c.r * shade, c.g * shade, c.b * shade};
      if (!values.empty()) {
        const int level = MetricLevel(
            key.metric, Between(values, lat, (x + .5) / 4.0 - 180.0));
        if (level >= 0) {
          const Color& field = colors[level];
          // Almost solid and with little shadow, to match the colour scale
          constexpr float kCover = .88f;
          const float light = 1.0f - .12f * night;
          c = {c.r + (field.r * light - c.r) * kCover,
               c.g + (field.g * light - c.g) * kCover,
               c.b + (field.b * light - c.b) * kCover};
        }
      }
      pixels[y * kWidth + x] =
          IM_COL32(static_cast<int>(c.r), static_cast<int>(c.g),
                   static_cast<int>(c.b), 255);
    }
  }
  picture_.Update(kWidth, kHeight, pixels);
  painted_ = key;
  has_picture_ = true;
}

void MapView::DrawLines(ImDrawList* list, const Projection& projection,
                        const std::vector<Line>& lines, ImU32 color,
                        float width) {
  std::vector<ImVec2> screen;
  const auto flush = [&] {
    if (screen.size() > 1) {
      list->AddPolyline(screen.data(), static_cast<int>(screen.size()), color,
                        width);
    }
    screen.clear();
  };
  const int first =
      !projection.flat()
          ? 0
          : static_cast<int>(std::floor((projection.west() + 180.0) / 360.0));
  const int last =
      !projection.flat()
          ? 0
          : static_cast<int>(std::floor((projection.east() + 180.0) / 360.0));
  for (int copy = first; copy <= last; ++copy) {
    const double shift = 360.0 * copy;
    for (const Line& line : lines) {
      if (projection.flat() && (line.east + shift < projection.west() ||
                                line.west + shift > projection.east() ||
                                line.north < projection.south() ||
                                line.south > projection.north())) {
        continue;
      }
      const Point* before = nullptr;
      ImVec2 last;
      for (const Point& p : line.points) {
        ImVec2 at;
        bool visible = projection.Project(p, &at);
        if (projection.flat()) {
          at = projection.Flat(p.lng + shift, p.lat);
          // The edges of the data are not coastlines.
          if (before != nullptr && std::fabs(p.lng) > 179.9f &&
              std::fabs(before->lng) > 179.9f) {
            flush();
          }
        } else if (before != nullptr && projection.Jumps(last, at)) {
          flush();
        }
        last = at;
        if (!visible) {
          flush();
        } else if (screen.empty() || std::fabs(at.x - screen.back().x) +
                                             std::fabs(at.y - screen.back().y) >
                                         1.0f) {
          screen.push_back(at);
        }
        before = &p;
      }
      flush();
    }
  }
}

void MapView::DrawPath(ImDrawList* list, const Projection& projection,
                       const std::vector<Place>& places, ImU32 color,
                       float width) {
  std::vector<ImVec2> screen;
  const auto flush = [&] {
    if (screen.size() > 1) {
      list->AddPolyline(screen.data(), static_cast<int>(screen.size()), color,
                        width);
    }
    screen.clear();
  };
  if (!projection.flat()) {
    for (const Place& place : places) {
      ImVec2 at;
      if (projection.Project(MakePoint<Point>(place.lat, place.lng), &at)) {
        if (!screen.empty() && projection.Jumps(screen.back(), at)) flush();
        screen.push_back(at);
      } else {
        flush();
      }
    }
    flush();
    return;
  }
  // Follow the line across 180 degrees, then draw it in each copy of the map.
  std::vector<Place> line;
  for (Place place : places) {
    if (!line.empty()) {
      place.lng = line.back().lng + WrapLongitude(place.lng - line.back().lng);
    }
    line.push_back(place);
  }
  for (int copy = -3; copy <= 3; ++copy) {
    for (const Place& place : line) {
      screen.push_back(projection.Flat(place.lng + 360.0 * copy, place.lat));
    }
    flush();
  }
}

void MapView::DrawRound(ImDrawList* list, const Projection& projection) const {
  if (projection.azimuthal()) {
    // Rings around the middle, because the place opposite is a whole circle.
    constexpr int kRings = 72;
    constexpr int kSpokes = 180;
    constexpr float kEdge = .9999f;
    std::vector<ImVec2> corners((kRings + 1) * (kSpokes + 1));
    std::vector<Place> places(corners.size());
    for (int r = 0; r <= kRings; ++r) {
      const double radius = projection.scale() * kEdge * r / kRings;
      for (int s = 0; s <= kSpokes; ++s) {
        const double turn = 2.0 * kPi * s / kSpokes;
        const ImVec2 at(
            projection.middle().x + static_cast<float>(radius * std::sin(turn)),
            projection.middle().y -
                static_cast<float>(radius * std::cos(turn)));
        const int i = r * (kSpokes + 1) + s;
        corners[i] = at;
        places[i] = projection.Unproject(at).value_or(Place());
      }
    }
    for (int r = 0; r < kRings; ++r) {
      for (int s = 0; s < kSpokes; ++s) {
        const int i = r * (kSpokes + 1) + s;
        const int all[4] = {i, i + 1, i + kSpokes + 2, i + kSpokes + 1};
        if (!ImGui::IsRectVisible(
                ImVec2(std::min({corners[all[0]].x, corners[all[1]].x,
                                 corners[all[2]].x, corners[all[3]].x}),
                       std::min({corners[all[0]].y, corners[all[1]].y,
                                 corners[all[2]].y, corners[all[3]].y})),
                ImVec2(std::max({corners[all[0]].x, corners[all[1]].x,
                                 corners[all[2]].x, corners[all[3]].x}),
                       std::max({corners[all[0]].y, corners[all[1]].y,
                                 corners[all[2]].y, corners[all[3]].y})))) {
          continue;
        }
        ImVec2 uv[4];
        for (int k = 0; k < 4; ++k) {
          // On the same side of 180 degrees as the outer corner
          const double lng =
              places[all[2]].lng +
              WrapLongitude(places[all[k]].lng - places[all[2]].lng);
          uv[k] = ImVec2(
              static_cast<float>(std::clamp((lng + 180.0) / 360.0, 0.0, 1.0)),
              static_cast<float>((90.0 - places[all[k]].lat) / 180.0));
        }
        list->AddImageQuad(picture_.ref(), corners[all[0]], corners[all[1]],
                           corners[all[2]], corners[all[3]], uv[0], uv[1],
                           uv[2], uv[3]);
      }
    }
    return;
  }
  constexpr int kColumns = 360 / kGlobeStep;
  constexpr int kRows = 180 / kGlobeStep;
  std::vector<ImVec2> corners((kRows + 1) * (kColumns + 1));
  std::vector<bool> visible(corners.size());
  for (int r = 0; r <= kRows; ++r) {
    for (int c = 0; c <= kColumns; ++c) {
      const int i = r * (kColumns + 1) + c;
      visible[i] = projection.Project(
          MakePoint<Point>(90.0 - r * kGlobeStep, c * kGlobeStep - 180.0),
          &corners[i]);
    }
  }
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kColumns; ++c) {
      const int i = r * (kColumns + 1) + c;
      const int below = i + kColumns + 1;
      if (!visible[i] && !visible[i + 1] && !visible[below] &&
          !visible[below + 1]) {
        continue;
      }
      const float u = static_cast<float>(c) / kColumns;
      const float v = static_cast<float>(r) / kRows;
      const float u2 = static_cast<float>(c + 1) / kColumns;
      const float v2 = static_cast<float>(r + 1) / kRows;
      list->AddImageQuad(picture_.ref(), corners[i], corners[i + 1],
                         corners[below + 1], corners[below], ImVec2(u, v),
                         ImVec2(u2, v), ImVec2(u2, v2), ImVec2(u, v2));
    }
  }
}

void MapView::DrawGrid(ImDrawList* list, const Projection& projection,
                       const Theme& theme) {
  const ImU32 color = ToColor32(theme.text, 60);
  const ImU32 text_color = ToColor32(theme.text, 190);
  const ImVec2 middle = projection.middle();
  const float scale = static_cast<float>(projection.scale());
  const float font = ImGui::GetFontSize();
  for (int turn = 0; turn < 360; turn += 30) {
    const float x = std::sin(static_cast<float>(turn * kDegToRad));
    const float y = -std::cos(static_cast<float>(turn * kDegToRad));
    list->AddLine(middle, ImVec2(middle.x + x * scale, middle.y + y * scale),
                  color);
    char text[16];
    std::snprintf(text, sizeof(text), "%d°", turn);
    const ImVec2 area = ImGui::CalcTextSize(text);
    const float far = scale + font * .9f;
    list->AddText(ImVec2(middle.x + x * far - area.x / 2.0f,
                         middle.y + y * far - area.y / 2.0f),
                  text_color, text);
  }
  for (int km = 5000; km < 20000; km += 5000) {
    const float radius =
        scale * static_cast<float>(projection.RadiusOf(km / kEarthRadius));
    list->AddCircle(middle, radius, color, 128);
    char text[16];
    std::snprintf(text, sizeof(text), "%d km", km);
    list->AddText(ImVec2(middle.x + 3.0f, middle.y + radius - font - 1.0f),
                  text_color, text);
  }
}

namespace {

void DrawSun(ImDrawList* list, ImVec2 at, float radius) {
  const ImU32 edge = IM_COL32(90, 50, 0, 200);
  const ImU32 color = IM_COL32(255, 196, 40, 255);
  for (const bool outline : {true, false}) {
    const float wider = outline ? radius * .16f : 0.0f;
    for (int i = 0; i < 8; ++i) {
      const float x = std::cos(static_cast<float>(i * kPi / 4.0));
      const float y = std::sin(static_cast<float>(i * kPi / 4.0));
      const float from = radius * .95f;
      const float to = radius * 1.4f + wider;
      list->AddLine(ImVec2(at.x + x * from, at.y + y * from),
                    ImVec2(at.x + x * to, at.y + y * to),
                    outline ? edge : color, radius * .22f + 2.0f * wider);
    }
    list->AddCircleFilled(at, radius * .78f + wider, outline ? edge : color);
  }
}

// Draws the Moon as it looks from the northern half of the Earth.
void DrawMoon(ImDrawList* list, ImVec2 at, float radius, double phase) {
  list->AddCircleFilled(at, radius * 1.14f, IM_COL32(20, 24, 40, 230));
  list->AddCircleFilled(at, radius, IM_COL32(88, 94, 116, 255));
  // The lit part is between the edge and the line where the Sun rises there.
  const float side = phase < 180.0 ? 1.0f : -1.0f;
  const float bend = side * static_cast<float>(std::cos(phase * kDegToRad));
  constexpr int kPoints = 20;
  for (int i = 0; i <= kPoints; ++i) {
    const float turn = static_cast<float>(kPi * i / kPoints);
    list->PathLineTo(ImVec2(at.x + side * radius * std::sin(turn),
                            at.y - radius * std::cos(turn)));
  }
  for (int i = kPoints - 1; i > 0; --i) {
    const float turn = static_cast<float>(kPi * i / kPoints);
    list->PathLineTo(ImVec2(at.x + bend * radius * std::sin(turn),
                            at.y - radius * std::cos(turn)));
  }
  if (MoonLight(phase) > .01) {
    list->PathFillConcave(IM_COL32(244, 240, 222, 255));
  } else {
    list->PathClear();
  }
}

}  // namespace

MapView::Clicks MapView::Draw(ImVec2 size,
                              const std::shared_ptr<const MapResult>& result,
                              const Circuit& circuit,
                              const std::optional<Place>& slice, double days,
                              Metric metric, const ColorSet& color_set,
                              const Theme& theme, MapCamera* camera) {
  Clicks clicks;
  size.x = std::max(size.x, 50.0f);
  size.y = std::max(size.y, 50.0f);
  const Key key = {result, days, metric, color_set, &theme};
  if (!has_picture_ || key.result != painted_.result ||
      key.days != painted_.days || key.metric != painted_.metric ||
      key.colors.palette != painted_.colors.palette ||
      key.theme != painted_.theme) {
    Paint(key);
  }

  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton(
      "map", size,
      ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
  const bool hovered = ImGui::IsItemHovered();
  const ImGuiIO& io = ImGui::GetIO();

  // Move and zoom.
  if (hovered && io.MouseWheel != 0.0f) {
    const auto before =
        Projection(origin, size, *camera).Unproject(io.MousePos);
    camera->zoom =
        std::clamp(camera->zoom * std::pow(1.2, io.MouseWheel), 1.0, kMaxZoom);
    const auto after = Projection(origin, size, *camera).Unproject(io.MousePos);
    if (before && after) {  // Keep the place under the pointer.
      camera->lat += before->lat - after->lat;
      camera->lng += WrapLongitude(before->lng - after->lng);
    }
  }
  if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
    const double scale = Projection(origin, size, *camera).scale();
    const bool flat = camera->kind == MapKind::kFlat;
    // Near the middle of the round maps
    const double degrees = flat                              ? 1.0 / scale
                           : camera->kind == MapKind::kGlobe ? kRadToDeg / scale
                           : camera->kind == MapKind::kEquidistant
                               ? 180.0 / scale
                               : 2.0 * kRadToDeg / scale;
    const double shrink =
        flat ? 1.0 : std::max(.3, std::cos(camera->lat * kDegToRad));
    camera->lng -= io.MouseDelta.x * degrees / shrink;
    camera->lat += io.MouseDelta.y * degrees;
  }
  camera->lng = WrapLongitude(camera->lng);
  double limit = 90.0;
  if (camera->kind == MapKind::kFlat) {
    const double scale = Projection(origin, size, *camera).scale();
    limit = std::max(0.0, 90.0 - size.y / 2.0 / scale);
  }
  camera->lat = std::clamp(camera->lat, -limit, limit);

  const Projection projection(origin, size, *camera);
  ImDrawList* list = ImGui::GetWindowDrawList();
  list->PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y),
                     true);
  if (!projection.flat()) {
    DrawBackdrop(theme, list, origin, size, projection.middle(),
                 static_cast<float>(projection.scale()));
    DrawRound(list, projection);
    list->AddCircle(projection.middle(), static_cast<float>(projection.scale()),
                    ToColor32(theme.own_panels ? theme.accent : 0x6e6e6e), 128,
                    1.5f);
  } else {
    const int first =
        static_cast<int>(std::floor((projection.west() + 180.0) / 360.0));
    const int last =
        static_cast<int>(std::floor((projection.east() + 180.0) / 360.0));
    for (int copy = first; copy <= last; ++copy) {
      list->AddImage(picture_.ref(),
                     projection.Flat(-180.0 + 360.0 * copy, 90.0),
                     projection.Flat(180.0 + 360.0 * copy, -90.0));
    }
  }

  const float scale = ImGui::GetStyle().FontScaleDpi;
  DrawLines(list, projection, borders_, ToColor32(theme.coast, 90), scale);
  DrawLines(list, projection, land_, ToColor32(theme.coast, 215), 1.2f * scale);
  if (projection.azimuthal()) DrawGrid(list, projection, theme);

  // The line where the Sun rises or sets
  const Place sun = SunPlace(days);
  std::vector<Place> places;
  for (int i = 0; i <= 120; ++i) {
    places.push_back(Travel(sun, i * 3.0, kPi / 2.0 * kEarthRadius));
  }
  DrawPath(list, projection, places, ToColor32(theme.path_edge, 170),
           4.0f * scale);
  DrawPath(list, projection, places, ToColor32(theme.terminator), 2.0f * scale);

  // The path between the stations
  double bearing = BearingDegrees(circuit.tx, circuit.rx);
  double km = DistanceKm(circuit.tx, circuit.rx);
  if (circuit.long_path) {
    bearing += 180.0;
    km = 2.0 * kPi * kEarthRadius - km;
  }
  places.clear();
  for (int i = 0; i <= 160; ++i) {
    places.push_back(Travel(circuit.tx, bearing, km * i / 160.0));
  }
  DrawPath(list, projection, places, ToColor32(theme.path_edge, 200),
           4.0f * scale);
  DrawPath(list, projection, places, ToColor32(theme.path), 2.0f * scale);
  if (slice) {
    bearing = BearingDegrees(circuit.tx, *slice);
    km = DistanceKm(circuit.tx, *slice);
    if (circuit.long_path) {
      bearing += 180.0;
      km = 2.0 * kPi * kEarthRadius - km;
    }
    places.clear();
    for (int i = 0; i <= 160; ++i) {
      places.push_back(Travel(circuit.tx, bearing, km * i / 160.0));
    }
    DrawPath(list, projection, places, ToColor32(theme.path_edge, 200),
             4.0f * scale);
    DrawPath(list, projection, places, ToColor32(theme.cursor), 2.0f * scale);
  }

  // The Sun and the Moon, where they are overhead. The globe hides those behind
  // it. The flat map repeats, so an icon on its edge is on both sides.
  const float icon = 9.0f * scale;
  const char* pointed_icon = nullptr;
  const auto sky = [&](const Place& place, const char* name, auto draw) {
    ImVec2 at;
    if (!projection.Project(MakePoint<Point>(place.lat, place.lng), &at)) {
      return;
    }
    const float turn =
        projection.flat() ? static_cast<float>(360.0 * projection.scale()) : 0;
    if (turn > 0.0f) {
      at.x -= turn * std::floor((at.x - origin.x + 2.0f * icon) / turn);
    }
    do {
      draw(at);
      if (hovered && std::hypot(io.MousePos.x - at.x, io.MousePos.y - at.y) <
                         1.4f * icon) {
        pointed_icon = name;
      }
      at.x += turn;
    } while (turn > 0.0f && at.x < origin.x + size.x + 2.0f * icon);
  };
  const double phase = MoonPhase(days);
  sky(MoonPlace(days), "Moon",
      [&](ImVec2 at) { DrawMoon(list, at, icon, phase); });
  sky(sun, "Sun", [&](ImVec2 at) { DrawSun(list, at, icon); });

  const auto mark = [&](const Place& place, ImU32 color, const char* name) {
    ImVec2 at;
    if (!projection.flat()) {
      if (!projection.Project(MakePoint<Point>(place.lat, place.lng), &at)) {
        return;
      }
    } else {
      at = projection.Flat(camera->lng + WrapLongitude(place.lng - camera->lng),
                           place.lat);
    }
    list->AddCircleFilled(at, 6.0f * scale, IM_COL32_WHITE);
    list->AddCircleFilled(at, 4.5f * scale, color);
    const ImVec2 text(at.x + 9.0f * scale, at.y - ImGui::GetFontSize() / 2.0f);
    const ImVec2 area = ImGui::CalcTextSize(name);
    list->AddRectFilled(ImVec2(text.x - 3.0f, text.y - 1.0f),
                        ImVec2(text.x + area.x + 3.0f, text.y + area.y + 1.0f),
                        ToColor32(theme.window, 225), 3.0f);
    list->AddText(text, ToColor32(theme.text), name);
  };
  if (slice) mark(*slice, ToColor32(theme.cursor), "Profile");
  mark(circuit.rx, ToColor32(theme.rx), "Receiver");
  mark(circuit.tx, ToColor32(theme.tx), "Transmitter");
  list->PopClipRect();

  // Choose places and show values.
  const auto pointed =
      hovered ? projection.Unproject(io.MousePos) : std::optional<Place>();
  const bool clicked = hovered &&
                       ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
                       io.MouseDragMaxDistanceSqr[0] <
                           io.MouseDragThreshold * io.MouseDragThreshold;
  if (pointed && clicked) clicks.rx = pointed;
  if (pointed && ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
    menu_place_ = *pointed;
    ImGui::OpenPopup("place");
  }
  if (ImGui::BeginPopup("place")) {
    ImGui::TextDisabled("%s  %s", ToLocator(menu_place_).c_str(),
                        FormatPlace(menu_place_).c_str());
    if (ImGui::MenuItem("Put the transmitter here")) clicks.tx = menu_place_;
    if (ImGui::MenuItem("Put the receiver here")) clicks.rx = menu_place_;
    if (ImGui::MenuItem("Show the vertical profile to here")) {
      clicks.slice = menu_place_;
    }
    ImGui::EndPopup();
  } else if (pointed && !ImGui::IsItemActive()) {
    ImGui::BeginTooltip();
    if (pointed_icon != nullptr && *pointed_icon == 'S') {
      ImGui::TextUnformatted("The Sun is overhead here.");
      ImGui::Separator();
    } else if (pointed_icon != nullptr) {
      ImGui::Text("The Moon is overhead here. %s, %.0f%% lit",
                  MoonPhaseName(phase), 100.0 * MoonLight(phase));
      ImGui::Separator();
    }
    ImGui::Text("%s  %s", ToLocator(*pointed).c_str(),
                FormatPlace(*pointed).c_str());
    ImGui::Text("%.0f km, bearing %.0f° from the transmitter",
                DistanceKm(circuit.tx, *pointed),
                BearingDegrees(circuit.tx, *pointed));
    if (result != nullptr) {
      const auto value = [&](Metric which) {
        return Between(Values(*result, which), pointed->lat, pointed->lng);
      };
      Prediction p;
      p.snr = value(Metric::kSnr);
      p.field = value(Metric::kField);
      p.power = value(Metric::kSUnits) * 6.0f - 127.0f;
      if (!std::isnan(p.snr)) {
        ImGui::Text("SNR %.0f dB, reliability %.0f%%", p.snr,
                    value(Metric::kReliability));
        ImGui::Text("%s, %s", FormatField(p.field).c_str(),
                    FormatSUnits(p.power).c_str());
        ImGui::Text("Open modes: %s", OpenModes(p, result->circuit));
      }
    }
    ImGui::EndTooltip();
  }
  return clicks;
}

}  // namespace gui
