#ifndef ITURHFPROP_GUI_CALENDAR_H_
#define ITURHFPROP_GUI_CALENDAR_H_

namespace gui {

inline constexpr int kFirstYear = 1900;
inline constexpr int kLastYear = 2100;

// Draws a button with a date that opens a calendar. Returns true if the user
// chose another day. `days` and `today` are counted as in sky.h.
bool DateButton(const char* id, int* days, int today, float width);

}  // namespace gui

#endif  // ITURHFPROP_GUI_CALENDAR_H_
