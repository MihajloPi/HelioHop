#ifndef ITURHFPROP_GUI_SPLASH_H_
#define ITURHFPROP_GUI_SPLASH_H_

#include "imgui.h"
#include "texture.h"

namespace gui {

// The picture of HelioHop, which covers the window for the first 3 seconds.
// The program calculates below it.
class Splash {
 public:
  // Loads the picture. Without one, there is no splash screen.
  Splash();

  // The colour around the picture, and in its corners
  static constexpr ImVec4 kBackground = {7 / 255.f, 10 / 255.f, 27 / 255.f, 1};

  bool visible() const { return visible_; }
  void Skip();

  // Draws over all windows. Call it after them, in the same frame.
  void Draw(float scale);

 private:
  Texture picture_;
  bool visible_ = false;
  double start_ = -1;  // The time of the first frame, in seconds
  double end_ = 0;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_SPLASH_H_
