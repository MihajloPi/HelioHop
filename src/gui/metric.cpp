#include "metric.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace gui {
ImU32 LevelColor(Metric metric, const ColorSet& colors, int level) {
  const unsigned rgb = metric == Metric::kModes
                           ? colors.modes[level]
                           : PaletteColor(colors.palette, level);
  return IM_COL32(rgb >> 16, rgb >> 8 & 255, rgb & 255, 255);
}

ImU32 TextOn(ImU32 color) {
  const int light = (color >> IM_COL32_R_SHIFT & 255) * 3 +
                    (color >> IM_COL32_G_SHIFT & 255) * 6 +
                    (color >> IM_COL32_B_SHIFT & 255);
  return light > 1300 ? IM_COL32(20, 20, 20, 255)
                      : IM_COL32(255, 255, 255, 255);
}

void DrawOpenModes(const Prediction& prediction, const Circuit& circuit,
                   const ColorSet& colors) {
  constexpr const char* kNames[] = {"FT8", "CW", "RTTY", "SSB"};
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
