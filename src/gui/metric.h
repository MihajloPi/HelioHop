#ifndef ITURHFPROP_GUI_METRIC_H_
#define ITURHFPROP_GUI_METRIC_H_

#include <string>
#include <vector>

#include "engine.h"
#include "imgui.h"

namespace gui {

// What the colours show.
enum class Metric { kReliability, kSnr, kField, kSUnits, kModes };
inline constexpr int kMetrics = 5;
inline constexpr int kPalettes = 8;

// The colours of the scale: a palette, and one colour for each mode.
struct ColorSet {
  int palette = 0;
  const unsigned* modes = nullptr;  // FT8, CW, RTTY and SSB, as 0xRRGGBB
};

const char* MetricName(Metric metric);
const char* PaletteName(int palette);

// Returns the number that the colours show, in the unit of the metric.
float MetricValue(Metric metric, const Prediction& prediction,
                  const Circuit& circuit);

// Returns the step on the colour scale, or -1 below the scale.
int MetricLevel(Metric metric, float value);
int MetricLevels(Metric metric);
const char* LevelName(Metric metric, int level);
ImU32 LevelColor(Metric metric, const ColorSet& colors, int level);
// Black or white, whichever is easier to read on the colour.
ImU32 TextOn(ImU32 color);

// Returns the value as short text, for a table cell.
std::string ShortValue(Metric metric, const Prediction& prediction,
                       const Circuit& circuit);

std::string FormatField(float dbuv);  // For example, "12 uV/m"
std::string FormatSUnits(float dbm);  // For example, "S7" or "S9+10"
const char* OpenModes(const Prediction& prediction, const Circuit& circuit);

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
