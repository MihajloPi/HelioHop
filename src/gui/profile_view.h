#ifndef ITURHFPROP_GUI_PROFILE_VIEW_H_
#define ITURHFPROP_GUI_PROFILE_VIEW_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "engine.h"
#include "imgui.h"
#include "metric.h"
#include "texture.h"
#include "theme.h"

namespace gui {

// Which rays the profile shows.
enum class ProfileRays { kBands, kAngles };

// Draws the ionosphere, the ground and the rays from the side.
class ProfileView {
 public:
  struct Look {
    ProfileRays rays = ProfileRays::kBands;
    Metric metric = Metric::kReliability;
    ColorSet colors;
    const Theme* theme = nullptr;
    bool to_receiver = true;
  };

  // Draws a button for each frequency, then the profile in a rectangle that
  // fills the window except for `below`. `names` belong to `result.bands`.
  // Returns the frequency that the user chose.
  std::optional<double> Draw(const std::shared_ptr<const ProfileResult>& result,
                             const std::vector<std::string>& names,
                             const Look& look, float below);

 private:
  class Frame;

  // Returns the button under the pointer, or -1.
  int DrawButtons(const ProfileResult& result,
                  const std::vector<std::string>& names, const Look& look,
                  std::optional<double>* chosen);
  void PaintSky(const std::shared_ptr<const ProfileResult>& result,
                const Theme& theme);
  void DrawSky(ImDrawList* list, const Frame& frame) const;
  // Explains the colours of the layers, with their critical frequencies at both
  // ends.
  static void DrawLayerKeys(const ProfileResult& result, const Look& look);
  static void DrawRay(ImDrawList* list, const Frame& frame, const Ray& ray,
                      const std::vector<ImU32>& colors, ImU32 rest,
                      float width);
  static void DrawTooltip(const Frame& frame, const ProfileResult& result);

  std::shared_ptr<const ProfileResult> painted_;
  const Theme* painted_theme_ = nullptr;
  Texture sky_;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_PROFILE_VIEW_H_
