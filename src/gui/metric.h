#ifndef ITURHFPROP_GUI_METRIC_H_
#define ITURHFPROP_GUI_METRIC_H_

#include <string>
#include <vector>

#include "engine.h"
#include "imgui.h"
#include "values.h"

namespace gui {

// The colours of the scale: a palette, and one colour for each mode.
struct ColorSet {
  int palette = 0;
  const unsigned* modes = nullptr;  // FT8, CW, RTTY and SSB, as 0xRRGGBB
};

ImU32 LevelColor(Metric metric, const ColorSet& colors, int level);
// Black or white, whichever is easier to read on the colour.
ImU32 TextOn(ImU32 color);

float LegendHeight();
// Draws the colour scale over the width of the window.
void DrawLegend(Metric metric, const ColorSet& colors);
// Draws the names of the open modes on their colours.
void DrawOpenModes(const Prediction& prediction, const Circuit& circuit,
                   const ColorSet& colors);

// The marks that explain a picture, in a row above it.
enum class KeyMark { kBox, kLine, kThickLine, kDashes, kDots };
// Draws a mark and its text after the last one, or on a new line if there is no
// room.
void DrawKey(KeyMark mark, ImU32 color, const std::string& text, bool first);

// Draws a line of dashes or dots, as in the row above a picture.
void DrawBrokenLine(ImDrawList* list, const std::vector<ImVec2>& points,
                    KeyMark mark, ImU32 color, float width);

// Text with an outline, to read it over a picture without a box behind it
void DrawOutlined(ImDrawList* list, ImVec2 at, ImU32 color, ImU32 outline,
                  const char* text);

}  // namespace gui

#endif  // ITURHFPROP_GUI_METRIC_H_
