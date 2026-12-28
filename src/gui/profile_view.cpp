#include "profile_view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "common.h"

namespace gui {
namespace {

constexpr int kSkyWidth = 240;  // Pixels of the picture of the sky
constexpr int kSkyHeight = 510;
constexpr double kShownKm = 510.0;  // Height of the picture

ImU32 Mix(ImU32 a, ImU32 b, float share) {
  const auto part = [&](int shift) {
    const float x = static_cast<float>(a >> shift & 255);
    const float y = static_cast<float>(b >> shift & 255);
    return static_cast<int>(x + (y - x) * share + .5f);
  };
  return IM_COL32(part(IM_COL32_R_SHIFT), part(IM_COL32_G_SHIFT),
                  part(IM_COL32_B_SHIFT), 255);
}

// The colour of a prediction, or `none` below the scale.
ImU32 ColorOf(const Prediction& p, const ProfileView::Look& look,
              const Circuit& circuit, ImU32 none) {
  if (!p.valid) return none;
  const int level =
      MetricLevel(look.metric, MetricValue(look.metric, p, circuit));
  return level < 0 ? none : LevelColor(look.metric, look.colors, level);
}

// Text on a background that keeps it readable.
void Label(ImDrawList* list, ImVec2 at, const char* text, const Theme& theme) {
  const ImVec2 area = ImGui::CalcTextSize(text);
  list->AddRectFilled(ImVec2(at.x - 3.0f, at.y - 1.0f),
                      ImVec2(at.x + area.x + 3.0f, at.y + area.y + 1.0f),
                      ToColor32(theme.window, 215), 3.0f);
  list->AddText(at, ToColor32(theme.text), text);
}

// The layers from the lowest to the highest. By night, D is gone, E1 and E2 are
// one E layer, and F1 and F2 are one F layer.
enum Layer { kD, kE1, kE2, kF1, kF2, kNoLayer };

// The colours of the layers on light and on dark styles, as 0xRRGGBB.
// Neighbours were checked for colour-blind readers.
constexpr unsigned kLayerColors[2][kNoLayer] = {
    {0xd6336c, 0xe8a200, 0x12866b, 0x2f9be8, 0x6a3fc4},
    {0xe0527f, 0xc48a14, 0x159a78, 0x3b9ff0, 0x8a5be0}};

// 0 by day and 1 by night, for the brightness of the sky. As on the map, it is
// dark when the Sun is 12 degrees down.
float NightShare(const Layers& layers) {
  return std::clamp(static_cast<float>((layers.zenith - 90.0) / 12.0), 0.0f,
                    1.0f);
}

bool IsMerged(const Layers& layers) { return NightShare(layers) >= .5f; }

// The layers are drawn as separate bands between these usual limits. The plasma
// itself has no such borders.
struct Limits {
  double low, high;  // km
};
Limits LayerLimits(const Layers& layers, Layer layer) {
  const bool merged = IsMerged(layers);
  const double middle = std::min(210.0, .85 * layers.hmf2);
  const double top = layers.hmf2 + 90.0;
  switch (layer) {
    case kD:
      return merged ? Limits{0.0, 0.0} : Limits{60.0, 87.0};
    case kE1:
      return merged ? Limits{95.0, 135.0} : Limits{93.0, 117.0};
    case kE2:
      return merged ? Limits{0.0, 0.0} : Limits{123.0, 144.0};
    case kF1:
      return merged ? Limits{0.0, 0.0} : Limits{152.0, middle - 3.0};
    case kF2:
      return merged ? Limits{std::max(160.0, .7 * layers.hmf2), top}
                    // A high F2 layer starts where that of Ionosphere does.
                    : Limits{std::max(middle + 3.0, .6 * layers.hmf2), top};
    default:
      return {0.0, 0.0};
  }
}

Layer LayerAt(const Layers& layers, double height) {
  for (const Layer layer : {kD, kE1, kE2, kF1, kF2}) {
    const Limits limits = LayerLimits(layers, layer);
    if (height >= limits.low && height < limits.high) return layer;
  }
  return kNoLayer;
}

const char* LayerName(const Layers& layers, Layer layer) {
  constexpr const char* kNames[] = {"D", "E1", "E2", "F1", "F2", ""};
  if (layer == kNoLayer || layer == kD || !IsMerged(layers)) {
    return kNames[layer];
  }
  return layer <= kE2 ? "E" : "F";
}

ImU32 LayerColor(Layer layer, bool dark) {
  return ToColor32(kLayerColors[dark][layer]);
}

// 1, 2 or 5 times a power of ten, for about `count` parts
double NiceStep(double range, double count) {
  const double raw = range / count;
  const double power = std::pow(10.0, std::floor(std::log10(raw)));
  const double part = raw / power;
  return power * (part < 1.5   ? 1.0
                  : part < 3.5 ? 2.0
                  : part < 7.5 ? 5.0
                               : 10.0);
}

}  // namespace

// From distance and height to the screen. The ground bends like the Earth, but
// not more than a part of the picture on long slices. The heights are larger
// than the distances.
class ProfileView::Frame {
 public:
  Frame(ImVec2 origin, ImVec2 size, double km, float font)
      : origin_(origin), size_(size), km_(km) {
    left_ = origin.x + font * 2.8f;
    right_ = origin.x + size.x - font * .8f;
    const float foot = origin.y + size.y - font * 2.1f;
    const float room = foot - origin.y;
    const double sagitta =
        km < 6000.0 ? kEarthRadius * (1.0 - std::cos(km / 2.0 / kEarthRadius))
                    : 1e9;
    const double bent = room * sagitta / (sagitta + kShownKm);
    bulge_ = static_cast<float>(std::min(bent, room * .2));
    scale_ = (room - bulge_) / static_cast<float>(kShownKm);
    foot_ = foot;
  }

  ImVec2 At(double km, double height) const {
    const float t = static_cast<float>(km / km_);
    return ImVec2(left_ + (right_ - left_) * t,
                  foot_ - bulge_ * 4.0f * t * (1.0f - t) -
                      static_cast<float>(height) * scale_);
  }
  double KmAt(float x) const { return (x - left_) / (right_ - left_) * km_; }
  double HeightAt(ImVec2 screen) const {
    return (At(KmAt(screen.x), 0.0).y - screen.y) / scale_;
  }

  ImVec2 origin() const { return origin_; }
  ImVec2 end() const {
    return ImVec2(origin_.x + size_.x, origin_.y + size_.y);
  }
  float left() const { return left_; }
  float right() const { return right_; }
  double km() const { return km_; }

 private:
  ImVec2 origin_;
  ImVec2 size_;
  double km_;
  float left_, right_, foot_;
  float bulge_;
  float scale_;  // Pixels per km of height
};

int ProfileView::DrawButtons(const ProfileResult& result,
                             const std::vector<std::string>& names,
                             const Look& look, std::optional<double>* chosen) {
  int pointed = -1;
  const ImGuiStyle& style = ImGui::GetStyle();
  const float end =
      ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
  const ImU32 none = ImGui::GetColorU32(ImGuiCol_FrameBg);
  for (size_t i = 0; i < result.bands.size() && i < names.size(); ++i) {
    const ProfileResult::Frequency& f = result.bands[i];
    const std::string text =
        names[i] + (f.arrival ? "  " + f.arrival->name : "  no ray");
    const float width =
        ImGui::CalcTextSize(text.c_str()).x + 2.0f * style.FramePadding.x;
    if (i > 0) {
      ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
      if (ImGui::GetCursorScreenPos().x + width > end) ImGui::NewLine();
    }
    const ImU32 color = ColorOf(f.prediction, look, result.circuit, none);
    ImGui::PushID(static_cast<int>(i));
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
    ImGui::PushStyleColor(ImGuiCol_Text, color == none
                                             ? ImGui::GetColorU32(ImGuiCol_Text)
                                             : TextOn(color));
    if (ImGui::SmallButton(text.c_str())) *chosen = f.mhz;
    ImGui::PopStyleColor(4);
    if (f.mhz == result.chosen.mhz) {
      ImGui::GetWindowDrawList()->AddRect(
          ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
          ImGui::GetColorU32(ImGuiCol_Text), style.FrameRounding, 0,
          2.0f * style.FontScaleDpi);
    }
    if (ImGui::IsItemHovered()) {
      pointed = static_cast<int>(i);
      const Prediction& p = f.prediction;
      std::string tip = names[i];
      char line[160];
      std::snprintf(line, sizeof(line), " (%g MHz)", f.mhz);
      tip += line;
      if (f.arrival) {
        std::snprintf(line, sizeof(line), "\nRay: %s, leaving at %.0f°",
                      f.arrival->name.c_str(), f.arrival->elevation);
        tip += line;
      } else {
        tip +=
            "\nNo ray arrives here on a median day. P.533 also counts\n"
            "the better days and scattered signals.";
      }
      if (p.valid) {
        std::snprintf(
            line, sizeof(line), "\nP.533: SNR %.0f dB, reliability %.0f%%%s%s",
            p.snr, p.reliability, f.p533_hops.empty() ? "" : ", strongest is ",
            f.p533_hops.c_str());
        tip += line;
      }
      ImGui::SetTooltip("%s", tip.c_str());
    }
    ImGui::PopID();
  }
  return pointed;
}

void ProfileView::PaintSky(const std::shared_ptr<const ProfileResult>& result,
                           const Theme& theme) {
  const Ionosphere& ionosphere = *result->ionosphere;
  const ImU32 air = ToColor32(theme.sea);
  std::vector<ImU32> pixels(kSkyWidth * kSkyHeight);
  std::vector<ImU32> column(kSkyHeight);
  for (int x = 0; x < kSkyWidth; ++x) {
    const double km = result->km * (x + .5) / kSkyWidth;
    const Layers layers = ionosphere.Between(km);
    const ImU32 sky =
        Mix(air, IM_COL32_BLACK, (theme.dark ? .5f : .4f) * NightShare(layers));
    std::fill_n(column.begin(), kSkyHeight, sky);
    for (const Layer layer : {kD, kE1, kE2, kF1, kF2}) {
      const Limits limits = LayerLimits(layers, layer);
      if (limits.high <= limits.low) continue;
      const ImU32 color = LayerColor(layer, theme.dark);
      const ImU32 fill = Mix(sky, color, .42f);
      const ImU32 edge = Mix(sky, color, .85f);
      const auto row = [](double height) {
        return std::clamp(
            static_cast<int>(kSkyHeight * (1.0 - height / kShownKm)), 0,
            kSkyHeight - 1);
      };
      const int top = row(limits.high);
      const int bottom = row(limits.low);
      for (int y = top; y <= bottom; ++y) {
        column[y] = y < top + 3 || y > bottom - 3 ? edge : fill;
      }
    }
    for (int y = 0; y < kSkyHeight; ++y) pixels[y * kSkyWidth + x] = column[y];
  }
  sky_.Update(kSkyWidth, kSkyHeight, pixels);
  painted_ = result;
  painted_theme_ = &theme;
}

void ProfileView::DrawSky(ImDrawList* list, const Frame& frame) const {
  constexpr int kStrips = 60;
  for (int i = 0; i < kStrips; ++i) {
    const float u = static_cast<float>(i) / kStrips;
    const float v = static_cast<float>(i + 1) / kStrips;
    list->AddImageQuad(sky_.ref(), frame.At(frame.km() * u, kShownKm),
                       frame.At(frame.km() * v, kShownKm),
                       frame.At(frame.km() * v, 0.0),
                       frame.At(frame.km() * u, 0.0), ImVec2(u, 0.0f),
                       ImVec2(v, 0.0f), ImVec2(v, 1.0f), ImVec2(u, 1.0f));
  }
}

void ProfileView::DrawLayerNames(ImDrawList* list, const Frame& frame,
                                 const ProfileResult& result,
                                 const Theme& theme) {
  const Ionosphere& ionosphere = *result.ionosphere;
  const float font = ImGui::GetFontSize();
  // The peak of the F2 layer
  constexpr int kPoints = 80;
  for (int i = 0; i < kPoints; i += 2) {
    const double a = frame.km() * i / kPoints;
    const double b = frame.km() * (i + 1) / kPoints;
    list->AddLine(frame.At(a, ionosphere.Between(a).hmf2),
                  frame.At(b, ionosphere.Between(b).hmf2),
                  ToColor32(theme.text, 110), ImGui::GetStyle().FontScaleDpi);
  }
  // At both ends, because one can have day and the other night
  const bool wide = frame.right() - frame.left() > font * 26.0f;
  for (const bool right : {false, true}) {
    if (right && !wide) break;
    const double km = frame.km() * (right ? .985 : .015);
    const Layers& layers = ionosphere.At(km);
    const bool merged = IsMerged(layers);
    float below = 1e9f;
    const float box = font * .55f;  // The colour of the layer
    const auto name = [&](Layer layer, double value, double height) {
      char text[32];
      if (value > 0.0) {
        std::snprintf(text, sizeof(text), "%s %.1f%s", LayerName(layers, layer),
                      value, layer == kF2 ? " MHz" : "");
      } else {
        std::snprintf(text, sizeof(text), "%s", LayerName(layers, layer));
      }
      const float indent = box + 4.0f;
      const ImVec2 area = ImGui::CalcTextSize(text);
      ImVec2 at = frame.At(km, height);
      at.x -= right ? area.x + indent : 0.0f;
      at.y = std::min(at.y - area.y / 2.0f, below - area.y - 2.0f);
      if (at.y < frame.origin().y) return;
      list->AddRectFilled(
          ImVec2(at.x - 3.0f, at.y - 1.0f),
          ImVec2(at.x + indent + area.x + 3.0f, at.y + area.y + 1.0f),
          ToColor32(theme.window, 215), 3.0f);
      const float top = at.y + (area.y - box) / 2.0f;
      list->AddRectFilled(ImVec2(at.x, top), ImVec2(at.x + box, top + box),
                          LayerColor(layer, theme.dark), 2.0f);
      list->AddText(ImVec2(at.x + indent, at.y), ToColor32(theme.text), text);
      below = at.y;
    };
    if (!merged) name(kD, 0.0, 75.0);
    name(kE1, layers.foe, 105.0);
    if (!merged) {
      name(kE2, 0.0, 135.0);
      name(kF1, layers.fof1, 180.0);
    }
    name(kF2, layers.fof2, layers.hmf2);
  }
}

// `colors` are for the hops that end on the ground, `rest` for what follows.
void ProfileView::DrawRay(ImDrawList* list, const Frame& frame, const Ray& ray,
                          const std::vector<ImU32>& colors, ImU32 rest,
                          float width) {
  const float unit = ImGui::GetStyle().FontScaleDpi;
  std::vector<ImVec2> piece;
  size_t hop = 0;
  float since = 60.0f * unit;  // From the last arrow
  const auto color = [&] { return hop < colors.size() ? colors[hop] : rest; };
  const auto flush = [&] {
    if (piece.size() > 1) {
      list->AddPolyline(piece.data(), static_cast<int>(piece.size()), color(),
                        width * unit);
    }
    piece.clear();
  };
  for (const Ray::Point& point : ray.points) {
    if (point.km > frame.km()) break;
    const ImVec2 at = frame.At(point.km, point.height);
    const bool ground = !piece.empty() && point.height <= 0.0f;
    if (!piece.empty()) {
      const ImVec2 from = piece.back();
      const float length = std::hypot(at.x - from.x, at.y - from.y);
      if (length < 3.0f && !ground) continue;
      since += length;
      if (since > 130.0f * unit && length > .5f) {
        since = 0.0f;
        const float x = (at.x - from.x) / length;
        const float y = (at.y - from.y) / length;
        const float size = (3.5f + 1.2f * width) * unit;
        list->AddTriangleFilled(
            ImVec2(at.x + x * size, at.y + y * size),
            ImVec2(at.x - x * size - y * size, at.y - y * size + x * size),
            ImVec2(at.x - x * size + y * size, at.y - y * size - x * size),
            color());
      }
    }
    piece.push_back(at);
    if (ground) {
      flush();
      ++hop;
      piece.push_back(at);
    }
  }
  flush();
}

void ProfileView::DrawTooltip(const Frame& frame, const ProfileResult& result) {
  const ImVec2 mouse = ImGui::GetIO().MousePos;
  const double km = frame.KmAt(mouse.x);
  const double height = frame.HeightAt(mouse);
  if (km < 0.0 || km > frame.km() || height > kShownKm) return;
  const Place place = result.At(km);
  const Layers& layers = result.ionosphere->At(km);
  ImGui::BeginTooltip();
  ImGui::Text("%.0f km: %s  %s", km, ToLocator(place).c_str(),
              FormatPlace(place).c_str());
  if (height > 0.0) {
    const Layer layer = LayerAt(result.ionosphere->Between(km), height);
    ImGui::Text("Height %.0f km%s%s, plasma frequency %.1f MHz", height,
                layer == kNoLayer ? "" : ", layer ", LayerName(layers, layer),
                result.ionosphere->PlasmaFrequency(km, height));
  }
  if (layers.fof1 > 0.0) {
    ImGui::Text("foE %.1f, foF1 %.1f, foF2 %.1f MHz", layers.foe, layers.fof1,
                layers.fof2);
  } else {
    ImGui::Text("foE %.1f, foF2 %.1f MHz", layers.foe, layers.fof2);
  }
  ImGui::Text("F2 peak at %.0f km, %s", layers.hmf2,
              layers.zenith < 90.0    ? "day"
              : layers.zenith < 102.0 ? "twilight"
                                      : "night");
  const int count = static_cast<int>(result.samples.size());
  const int i =
      std::clamp(static_cast<int>(km / frame.km() * count), 0, count - 1);
  const Prediction& p = result.samples[i].prediction;
  if (p.valid) {
    ImGui::Text("On the ground at %g MHz: SNR %.0f dB, reliability %.0f%%",
                result.chosen.mhz, p.snr, p.reliability);
  }
  ImGui::EndTooltip();
}

std::optional<double> ProfileView::Draw(
    const std::shared_ptr<const ProfileResult>& result,
    const std::vector<std::string>& names, const Look& look, float below) {
  std::optional<double> chosen;
  if (result == nullptr) return chosen;
  if (result->ionosphere == nullptr) {
    ImGui::TextWrapped("The two ends must be at least 10 km apart.");
    return chosen;
  }
  const Theme& theme = *look.theme;
  const bool bands = look.rays == ProfileRays::kBands;
  const int pointed = bands ? DrawButtons(*result, names, look, &chosen) : -1;

  const float font = ImGui::GetFontSize();
  const float unit = ImGui::GetStyle().FontScaleDpi;
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.x = std::max(size.x, font * 14.0f);
  size.y = std::max(size.y - below, font * 9.0f);
  ImGui::InvisibleButton("profile", size);
  const bool hovered = ImGui::IsItemHovered();
  if (painted_ != result || painted_theme_ != &theme) PaintSky(result, theme);

  const Frame frame(origin, size, result->km, font);
  ImDrawList* list = ImGui::GetWindowDrawList();
  list->PushClipRect(origin, frame.end(), true);
  DrawSky(list, frame);

  // The Earth, with what P.533 predicts for the chosen frequency
  constexpr int kStrips = 60;
  // Smooth edges would leave lines between the parts.
  const ImDrawListFlags flags = list->Flags;
  list->Flags &= ~ImDrawListFlags_AntiAliasedFill;
  for (int i = 0; i < kStrips; ++i) {
    const ImVec2 a = frame.At(frame.km() * i / kStrips, 0.0);
    const ImVec2 b = frame.At(frame.km() * (i + 1) / kStrips, 0.0);
    list->AddQuadFilled(a, b, ImVec2(b.x, frame.end().y),
                        ImVec2(a.x, frame.end().y), ToColor32(theme.land));
  }
  const ImU32 none = ToColor32(theme.text, 45);
  const int count = static_cast<int>(result->samples.size());
  for (int i = 0; i < count; ++i) {
    const ImVec2 a = frame.At(frame.km() * i / count, 0.0);
    const ImVec2 b = frame.At(frame.km() * (i + 1) / count, 0.0);
    list->AddQuadFilled(
        a, b, ImVec2(b.x, b.y + 7.0f * unit), ImVec2(a.x, a.y + 7.0f * unit),
        ColorOf(result->samples[i].prediction, look, result->circuit, none));
  }
  list->Flags = flags;

  // The scales
  for (int height = 100; height <= 500; height += 100) {
    const ImVec2 at = frame.At(0.0, height);
    const std::string text = std::to_string(height);
    list->AddText(ImVec2(at.x - ImGui::CalcTextSize(text.c_str()).x - 5.0f,
                         at.y - font / 2.0f),
                  ToColor32(theme.text), text.c_str());
    list->AddLine(at, ImVec2(at.x + 5.0f * unit, at.y),
                  ToColor32(theme.text, 160), unit);
  }
  const double step =
      NiceStep(frame.km(), (frame.right() - frame.left()) / (font * 6.0f));
  for (double km = step; km < frame.km() * .97; km += step) {
    const ImVec2 at = frame.At(km, 0.0);
    char text[32];
    std::snprintf(text, sizeof(text), "%.0f km", km);
    const float half = ImGui::CalcTextSize(text).x / 2.0f;
    if (at.x + half > frame.right() - font * 3.0f) continue;
    list->AddLine(ImVec2(at.x, at.y + 7.0f * unit),
                  ImVec2(at.x, at.y + 11.0f * unit), ToColor32(theme.text, 160),
                  unit);
    list->AddText(ImVec2(at.x - half, at.y + 11.0f * unit),
                  ToColor32(theme.text), text);
  }

  // The rays: first those that don't matter, then the others.
  const ImU32 weak = ToColor32(theme.text, 90);
  const bool far = frame.km() > 6000.0;  // Many hops, so fewer rays
  const ImU32 halo = ToColor32(theme.window, 200);
  // The labels in use, as x and y. Those of the layers are at the ends.
  std::vector<float> taken;
  if (bands) {
    const auto draw = [&](size_t i, float width) {
      const ProfileResult::Frequency& f = result->bands[i];
      const Ray& ray = f.arrival ? f.arrival->ray : f.missed;
      const ImU32 color =
          f.arrival ? ColorOf(f.prediction, look, result->circuit, weak) : weak;
      const std::vector<ImU32> colors(ray.landings.size(), color);
      if (f.arrival || width > 2.0f) {  // Keeps it clear of the layers.
        DrawRay(list, frame, ray, std::vector<ImU32>(ray.landings.size(), halo),
                halo, width + 3.0f);
      }
      DrawRay(list, frame, ray, colors, color, width);
    };
    for (size_t i = 0; i < result->bands.size(); ++i) {
      if (result->bands[i].arrival) draw(i, 1.8f);
    }
    int strong = pointed;
    for (size_t i = 0; i < result->bands.size() && pointed < 0; ++i) {
      if (result->bands[i].mhz == result->chosen.mhz) {
        strong = static_cast<int>(i);
      }
    }
    if (strong >= 0) draw(strong, 3.2f);
    // Each name stands at the top of one of the hops. The highlighted frequency
    // comes first, then those that work.
    std::vector<size_t> order;
    for (size_t i = 0; i < result->bands.size() && i < names.size(); ++i) {
      if (result->bands[i].arrival) order.push_back(i);
    }
    const auto rank = [&](size_t i) {
      if (static_cast<int>(i) == strong) return 0;
      return ColorOf(result->bands[i].prediction, look, result->circuit,
                     weak) == weak
                 ? 2
                 : 1;
    };
    std::stable_sort(order.begin(), order.end(),
                     [&](size_t a, size_t b) { return rank(a) < rank(b); });
    for (const size_t i : order) {
      const Ray& ray = result->bands[i].arrival->ray;
      const ImVec2 area = ImGui::CalcTextSize(names[i].c_str());
      bool placed = false;
      for (size_t hop = 0; hop < ray.landings.size() && !placed; ++hop) {
        const double from = hop == 0 ? 0.0 : ray.landings[hop - 1].km;
        const double to = ray.landings[hop].km;
        const Ray::Point* top = nullptr;
        for (const Ray::Point& p : ray.points) {
          if (p.km < from || p.km > to) continue;
          if (top == nullptr || p.height > top->height) top = &p;
        }
        if (top == nullptr) continue;
        ImVec2 at = frame.At(top->km, top->height);
        at.x -= area.x / 2.0f;
        at.y -= area.y + 5.0f * unit;
        const float ends = font * 6.0f;
        bool free =
            at.x > frame.left() + ends && at.x + area.x < frame.right() - ends;
        for (size_t t = 0; t < taken.size(); t += 2) {
          if (std::fabs(taken[t] - at.x) < area.x + 10.0f &&
              std::fabs(taken[t + 1] - at.y) < area.y + 3.0f) {
            free = false;
          }
        }
        if (!free) continue;
        Label(list, at, names[i].c_str(), theme);
        taken.push_back(at.x);
        taken.push_back(at.y);
        placed = true;
      }
    }
  } else {
    const auto color_at = [&](double km) {
      const int i =
          std::clamp(static_cast<int>(km / frame.km() * count), 0, count - 1);
      return ColorOf(result->samples[i].prediction, look, result->circuit,
                     weak);
    };
    const auto draw = [&](const Ray& ray, float width) {
      std::vector<ImU32> colors;
      for (const Ray::Landing& landing : ray.landings) {
        colors.push_back(color_at(std::min(landing.km, frame.km())));
      }
      DrawRay(list, frame, ray, colors,
              ray.escaped ? weak : color_at(frame.km()), width);
    };
    for (const bool escaped : {true, false}) {
      for (size_t i = 0; i < result->fan.size(); i += far ? 3 : 1) {
        const Ray& ray = result->fan[i];
        if (ray.escaped == escaped) draw(ray, escaped ? 1.0f : 1.6f);
      }
    }
    if (result->chosen.arrival) {
      const Ray& ray = result->chosen.arrival->ray;
      DrawRay(list, frame, ray, std::vector<ImU32>(ray.landings.size(), halo),
              halo, 6.2f);
      const ImU32 color =
          ColorOf(result->chosen.prediction, look, result->circuit, weak);
      DrawRay(list, frame, ray, std::vector<ImU32>(ray.landings.size(), color),
              color, 3.2f);
    }
    // The skip zone, where no ray comes down
    const std::optional<double> skip = result->chosen.skip;
    const double end = std::min(skip.value_or(frame.km()), frame.km());
    if (!skip || *skip > 60.0) {
      constexpr int kParts = 40;
      ImVec2 points[kParts + 1];
      for (int i = 0; i <= kParts; ++i) {
        points[i] = frame.At(end * i / kParts, 0.0);
        points[i].y -= 2.5f * unit;
      }
      list->AddPolyline(points, kParts + 1, ToColor32(theme.error),
                        4.0f * unit);
      char text[64];
      if (skip) {
        std::snprintf(text, sizeof(text), "Skip zone, %.0f km", *skip);
      } else {
        std::snprintf(text, sizeof(text), "No ray comes back");
      }
      const float width = ImGui::CalcTextSize(text).x;
      const ImVec2 middle = frame.At(end / 2.0, 0.0);
      Label(
          list,
          ImVec2(std::max(middle.x - width / 2.0f, frame.left() + font * 1.8f),
                 middle.y - font * 1.6f),
          text, theme);
    }
  }
  DrawLayerNames(list, frame, *result, theme);

  // The two ends
  const auto mark = [&](double km, unsigned color, const char* text) {
    const ImVec2 at = frame.At(km, 0.0);
    list->AddCircleFilled(at, 6.0f * unit, IM_COL32_WHITE);
    list->AddCircleFilled(at, 4.5f * unit, ToColor32(color));
    const float width = ImGui::CalcTextSize(text).x;
    const float x = std::clamp(at.x - width / 2.0f, frame.origin().x + 3.0f,
                               frame.end().x - width - 3.0f);
    list->AddText(ImVec2(x, at.y + 11.0f * unit), ToColor32(theme.text), text);
  };
  mark(0.0, theme.tx, "TX");
  mark(frame.km(), theme.rx,
       look.to_receiver ? "RX" : ToLocator(result->circuit.rx).c_str());
  list->PopClipRect();
  if (hovered) DrawTooltip(frame, *result);
  return chosen;
}

}  // namespace gui
