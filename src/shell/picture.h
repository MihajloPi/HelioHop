#ifndef HELIOHOP_SHELL_PICTURE_H_
#define HELIOHOP_SHELL_PICTURE_H_

#include <string>

#include "engine.h"
#include "terminal.h"
#include "values.h"

namespace shell {

// The colour of a step on the scale of a value
unsigned LevelRgb(gui::Metric metric, int level);

// Returns a row that explains the colours, or the digits without colours.
std::string Legend(const Terminal& terminal, gui::Metric metric);

// Returns a map of the world as text. `days` is the time for the Sun, in days
// from the start of 1970, UTC.
std::string WorldMap(const Terminal& terminal, const gui::MapResult& map,
                     const gui::Circuit& circuit, gui::Metric metric,
                     double days);

}  // namespace shell

#endif  // HELIOHOP_SHELL_PICTURE_H_
