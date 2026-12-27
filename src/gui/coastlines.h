#ifndef ITURHFPROP_GUI_COASTLINES_H_
#define ITURHFPROP_GUI_COASTLINES_H_

#include <cstdint>

namespace gui {

// Each line starts with a longitude and a latitude. The next pairs are steps
// from the point before. The unit is 1/20 degree. The sizes are the numbers of
// points of the lines. The land lines are closed.
extern const std::int16_t kLandSteps[];
extern const std::int16_t kLandSizes[];
extern const int kLandCount;
extern const std::int16_t kBorderSteps[];
extern const std::int16_t kBorderSizes[];
extern const int kBorderCount;

}  // namespace gui

#endif  // ITURHFPROP_GUI_COASTLINES_H_
