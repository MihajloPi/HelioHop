#ifndef ITURHFPROP_GUI_THEME_H_
#define ITURHFPROP_GUI_THEME_H_

#include "imgui.h"

namespace gui {

// What is drawn behind the globe.
enum class Backdrop { kNone, kStars, kSunset, kGrid };

// A style of the whole program. Colours are 0xRRGGBB.
struct Theme {
  const char* name;
  bool dark;
  bool own_panels;  // Uses the panel colours below, not those of Dear ImGui.
  bool mono;        // Uses the font with a fixed width.
  float rounding;
  Backdrop backdrop;
  bool scan_lines;
  int palette;        // The colour scale that belongs to the style
  unsigned modes[4];  // FT8, CW, RTTY and SSB

  // Panels
  unsigned window, frame, title, border, text, muted, accent, error;

  // Charts
  unsigned line, halo;  // The MUF
  unsigned cursor;      // The chosen hour and frequency
  unsigned series;      // The SNR by hour

  // Map
  unsigned land, sea, coast, terminator, path, path_edge, tx, rx;
};

inline constexpr int kThemes = 5;
const Theme& GetTheme(int theme);

ImU32 ToColor32(unsigned rgb, int alpha = 255);

// Sets the colours and the shapes of the panels.
void ApplyTheme(const Theme& theme, ImGuiStyle* style);

// Draws the background of the globe in a rectangle.
void DrawBackdrop(const Theme& theme, ImDrawList* list, ImVec2 origin,
                  ImVec2 size, ImVec2 middle, float radius);

// Draws the lines of an old screen over the main window.
void DrawScanLines(float scale);

}  // namespace gui

#endif  // ITURHFPROP_GUI_THEME_H_
