#include "metric.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace gui {
namespace {

constexpr int kSteps = 9;

struct MetricInfo {
  const char* name;
  float first;  // The lower end of the first colour
  float step;
  const char* ticks[kSteps];
};

constexpr MetricInfo kInfo[] = {
    {"Reliability",
     10.0f,
     10.0f,
     {"10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%"}},
    {"SNR (dB)",
     -20.0f,
     10.0f,
     {"-20 dB", "-10", "0", "10", "20", "30", "40", "50", "60"}},
    {"Field strength (µV/m)",
     -20.0f,
     10.0f,
     {"0.1 µV/m", "0.32", "1", "3.2", "10", "32", "100", "320", "1000"}},
    {"S-units",
     1.0f,
     1.0f,
     {"S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9"}},
    {"Open modes",
     0.0f,
     1.0f,
     {"FT8 only", "+ CW", "+ RTTY", "+ SSB", "", "", "", "", ""}},
};

constexpr const char* kPaletteNames[] = {"Portland", "Jet",   "Blackbody",
                                         "Earth",    "Greys", "Neon",
                                         "Hologram", "Amber"};
constexpr unsigned kColors[][kSteps] = {
    {0x0b599b, 0x0a7fb4, 0x57a18f, 0xbec255, 0xf2c438, 0xf2a638, 0xef8235,
     0xe4502a, 0xd91e1e},
    {0x0035a6, 0x0288cb, 0x04dff1, 0x4affb8, 0xbaff47, 0xfed500, 0xfc6300,
     0xec0000, 0x800000},
    {0x800000, 0xe61700, 0xe68c00, 0xead926, 0xf3e984, 0xfcfae3, 0xe6f1ff,
     0xc3dcff, 0xa0c8ff},
    {0x04b7a4, 0x3dd429, 0xa7df2f, 0xcec22b, 0x906a1b, 0x8f653b, 0xb4987c,
     0xdaccbe, 0xffffff},
    {0x1c1c1c, 0x393939, 0x555555, 0x717171, 0x8e8e8e, 0xaaaaaa, 0xc6c6c6,
     0xe3e3e3, 0xffffff},
    {0x3a1f86, 0x5a2db0, 0x8234c9, 0xae3fd0, 0xd64fc6, 0xfa64b0, 0xff8794,
     0xffb27a, 0xffe08a},
    {0x0c4468, 0x0d5f8a, 0x107cae, 0x1799cb, 0x25b6e0, 0x4bd1ee, 0x82e6f4,
     0xb8f6f2, 0xf0fff8},
    {0x4a2c07, 0x673d0a, 0x87510d, 0xa86811, 0xcb8016, 0xea9a22, 0xffb545,
     0xffd27d, 0xfff0c2},
};

// The SNR in 2500 Hz that FT8, CW, RTTY and SSB need, in dB.
constexpr float kModeSnr[] = {-20.0f, -10.0f, -5.0f, 10.0f};
constexpr int kModeCount = 4;

const MetricInfo& Info(Metric metric) {
  return kInfo[static_cast<int>(metric)];
}

}  // namespace

const char* MetricName(Metric metric) { return Info(metric).name; }
const char* PaletteName(int palette) { return kPaletteNames[palette]; }

float MetricValue(Metric metric, const Prediction& prediction,
                  const Circuit& circuit) {
  switch (metric) {
    case Metric::kReliability:
      return prediction.reliability;
    case Metric::kField:
      return prediction.field;
    case Metric::kSUnits:  // S9 is -73 dBm, and one unit is 6 dB.
      return (prediction.power + 127.0f) / 6.0f;
    case Metric::kModes:  // The SNR in 2500 Hz
      return prediction.snr +
             static_cast<float>(10.0 * std::log10(circuit.bandwidth / 2500.0));
    case Metric::kSnr:
      break;
  }
  return prediction.snr;
}

int MetricLevel(Metric metric, float value) {
  if (metric == Metric::kModes) {
    int level = -1;
    while (level + 1 < kModeCount && value >= kModeSnr[level + 1]) ++level;
    return level;
  }
  const MetricInfo& info = Info(metric);
  if (!(value >= info.first)) return -1;
  return static_cast<int>(
      std::min(kSteps - 1.0f, (value - info.first) / info.step));
}

int MetricLevels(Metric metric) {
  return metric == Metric::kModes ? kModeCount : kSteps;
}

const char* LevelName(Metric metric, int level) {
  return Info(metric).ticks[level];
}

ImU32 LevelColor(Metric metric, const ColorSet& colors, int level) {
  const unsigned rgb = metric == Metric::kModes
                           ? colors.modes[level]
                           : kColors[colors.palette][level];
  return IM_COL32(rgb >> 16, rgb >> 8 & 255, rgb & 255, 255);
}

ImU32 TextOn(ImU32 color) {
  const int light = (color >> IM_COL32_R_SHIFT & 255) * 3 +
                    (color >> IM_COL32_G_SHIFT & 255) * 6 +
                    (color >> IM_COL32_B_SHIFT & 255);
  return light > 1300 ? IM_COL32(20, 20, 20, 255)
                      : IM_COL32(255, 255, 255, 255);
}

std::string FormatField(float dbuv) {
  const double value = std::pow(10.0, dbuv / 20.0);
  if (value < 0.01) return "under 0.01 µV/m";
  char text[32];
  if (value >= 1000.0) {
    std::snprintf(text, sizeof(text), "%.1f mV/m", value / 1000.0);
  } else {
    std::snprintf(text, sizeof(text), "%.*f µV/m",
                  value < 1.0    ? 2
                  : value < 10.0 ? 1
                                 : 0,
                  value);
  }
  return text;
}

std::string FormatSUnits(float dbm) {
  dbm = std::round(dbm);  // The windows also show whole numbers.
  if (dbm < -121.0f) return "under S1";
  if (dbm < -70.0f) {
    return "S" +
           std::to_string(std::min(9, static_cast<int>((dbm + 127.0f) / 6.0f)));
  }
  return "S9+" + std::to_string(
                     static_cast<int>(std::lround((dbm + 73.0f) / 5.0f)) * 5);
}

const char* OpenModes(const Prediction& prediction, const Circuit& circuit) {
  switch (MetricLevel(Metric::kModes,
                      MetricValue(Metric::kModes, prediction, circuit))) {
    case 0:
      return "FT8";
    case 1:
      return "FT8, CW";
    case 2:
      return "FT8, CW, RTTY";
    case 3:
      return "FT8, CW, RTTY, SSB";
    default:
      return "none";
  }
}

std::string ShortValue(Metric metric, const Prediction& prediction,
                       const Circuit& circuit) {
  const float value = MetricValue(metric, prediction, circuit);
  const int level = MetricLevel(metric, value);
  if (level < 0) return "";
  constexpr const char* kModeNames[] = {"FT8", "CW", "RY", "SSB"};
  char text[32];
  switch (metric) {
    case Metric::kSUnits:
      return value >= 9.8f ? "+" + std::to_string(static_cast<int>(
                                       std::lround((value - 9) * 6)))
                           : "S" + std::to_string(static_cast<int>(value));
    case Metric::kModes:
      return kModeNames[level];
    case Metric::kField: {
      const double field = std::pow(10.0, value / 20.0);
      std::snprintf(text, sizeof(text), field < 1.0 ? "%.1f" : "%.0f", field);
      return text;
    }
    default:
      // Adding zero turns "-0" into "0".
      std::snprintf(text, sizeof(text), "%.0f", std::round(value) + 0.0f);
      return text;
  }
}

void DrawOpenModes(const Prediction& prediction, const Circuit& circuit,
                   const ColorSet& colors) {
  constexpr const char* kNames[kModeCount] = {"FT8", "CW", "RTTY", "SSB"};
  const int last = MetricLevel(
      Metric::kModes, MetricValue(Metric::kModes, prediction, circuit));
  if (last < 0) ImGui::TextUnformatted("none");
  const float pad = ImGui::GetFontSize() * .3f;
  for (int i = 0; i <= last; ++i) {
    const ImVec2 area = ImGui::CalcTextSize(kNames[i]);
    const ImVec2 size(area.x + 2.0f * pad, area.y);
    if (i > 0) {
      ImGui::SameLine(0.0f, pad);
      if (ImGui::GetContentRegionAvail().x < size.x) ImGui::NewLine();
    }
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const ImU32 color = LevelColor(Metric::kModes, colors, i);
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->AddRectFilled(at, ImVec2(at.x + size.x, at.y + size.y), color,
                        std::min(ImGui::GetStyle().FrameRounding, 4.0f));
    list->AddText(ImVec2(at.x + pad, at.y), TextOn(color), kNames[i]);
    ImGui::Dummy(size);
  }
}

void DrawLegend(Metric metric, const ColorSet& colors) {
  ImDrawList* list = ImGui::GetWindowDrawList();
  const ImVec2 start = ImGui::GetCursorScreenPos();
  const int count = MetricLevels(metric);
  const float width = ImGui::GetContentRegionAvail().x / count;
  const float height = ImGui::GetFontSize() * .7f;
  for (int i = 0; i < count; ++i) {
    const ImVec2 a(start.x + i * width, start.y);
    list->AddRectFilled(a, ImVec2(a.x + width, a.y + height),
                        LevelColor(metric, colors, i));
    list->AddText(ImVec2(a.x + 2.0f, a.y + height + 2.0f),
                  ImGui::GetColorU32(ImGuiCol_Text), LevelName(metric, i));
  }
  ImGui::Dummy(ImVec2(count * width, LegendHeight()));
}

float LegendHeight() { return ImGui::GetFontSize() * 1.7f + 4.0f; }

void DrawKey(KeyMark mark, ImU32 color, const std::string& text, bool first) {
  const ImGuiStyle& style = ImGui::GetStyle();
  const float font = ImGui::GetFontSize();
  const float sample = mark == KeyMark::kBox ? font * .7f : font * 2.0f;
  const float gap = font * .35f;
  const ImVec2 area = ImGui::CalcTextSize(text.c_str());
  const float width = sample + gap + area.x;
  if (!first) {
    const float end =
        ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    ImGui::SameLine(0.0f, font * .9f);
    if (ImGui::GetCursorScreenPos().x + width > end) ImGui::NewLine();
  }
  const ImVec2 at = ImGui::GetCursorScreenPos();
  ImDrawList* list = ImGui::GetWindowDrawList();
  const float middle = at.y + area.y / 2.0f;
  const float unit = style.FontScaleDpi;
  const std::vector<ImVec2> line = {ImVec2(at.x, middle),
                                    ImVec2(at.x + sample, middle)};
  switch (mark) {
    case KeyMark::kBox:
      list->AddRectFilled(ImVec2(at.x, middle - sample / 2.0f),
                          ImVec2(at.x + sample, middle + sample / 2.0f), color,
                          2.0f * unit);
      break;
    case KeyMark::kLine:
    case KeyMark::kThickLine:
      list->AddLine(line[0], line[1], color,
                    (mark == KeyMark::kLine ? 1.6f : 2.8f) * unit);
      break;
    default:
      DrawBrokenLine(list, line, mark, color, 1.6f * unit);
  }
  list->AddText(ImVec2(at.x + sample + gap, at.y),
                ImGui::GetColorU32(ImGuiCol_Text), text.c_str());
  ImGui::Dummy(ImVec2(width, area.y));
}

void DrawBrokenLine(ImDrawList* list, const std::vector<ImVec2>& points,
                    KeyMark mark, ImU32 color, float width) {
  const float unit = ImGui::GetStyle().FontScaleDpi;
  const float dash = (mark == KeyMark::kDots ? 2.0f : 9.0f) * unit;
  const float period = dash + (mark == KeyMark::kDots ? 4.0f : 5.0f) * unit;
  float place = 0.0f;  // Within the period
  for (size_t i = 0; i + 1 < points.size(); ++i) {
    const ImVec2 a = points[i];
    const ImVec2 b = points[i + 1];
    const float length = std::hypot(b.x - a.x, b.y - a.y);
    if (length <= 0.0f) continue;
    const auto at = [&](float along) {
      const float share = along / length;
      return ImVec2(a.x + (b.x - a.x) * share, a.y + (b.y - a.y) * share);
    };
    for (float along = -place; along < length; along += period) {
      const float from = std::max(along, 0.0f);
      const float to = std::min(along + dash, length);
      if (to > from) list->AddLine(at(from), at(to), color, width);
    }
    place = std::fmod(place + length, period);
  }
}

void DrawOutlined(ImDrawList* list, ImVec2 at, ImU32 color, ImU32 outline,
                  const char* text) {
  const float far = 1.5f * ImGui::GetStyle().FontScaleDpi;
  for (int x = -1; x <= 1; ++x) {
    for (int y = -1; y <= 1; ++y) {
      if (x == 0 && y == 0) continue;
      list->AddText(ImVec2(at.x + x * far, at.y + y * far), outline, text);
    }
  }
  list->AddText(at, color, text);
}

}  // namespace gui
