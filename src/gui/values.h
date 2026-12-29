#ifndef ITURHFPROP_GUI_VALUES_H_
#define ITURHFPROP_GUI_VALUES_H_

#include <string>

#include "engine.h"

namespace gui {

// What the colours show.
enum class Metric { kReliability, kSnr, kField, kSUnits, kModes };
inline constexpr int kMetrics = 5;
inline constexpr int kPalettes = 8;

const char* MetricName(Metric metric);
const char* PaletteName(int palette);
// The colour of a step on the scale, as 0xRRGGBB
unsigned PaletteColor(int palette, int level);

// Returns the number that the colours show, in the unit of the metric.
float MetricValue(Metric metric, const Prediction& prediction,
                  const Circuit& circuit);

// Returns the step on the colour scale, or -1 below the scale.
int MetricLevel(Metric metric, float value);
int MetricLevels(Metric metric);
const char* LevelName(Metric metric, int level);

// Returns the value as short text, for a table cell.
std::string ShortValue(Metric metric, const Prediction& prediction,
                       const Circuit& circuit);

std::string FormatField(float dbuv);  // For example, "12 uV/m"
std::string FormatSUnits(float dbm);  // For example, "S7" or "S9+10"
const char* OpenModes(const Prediction& prediction, const Circuit& circuit);

}  // namespace gui

#endif  // ITURHFPROP_GUI_VALUES_H_
