#ifndef ITURHFPROP_GUI_TEXTURE_H_
#define ITURHFPROP_GUI_TEXTURE_H_

#include <cstdint>
#include <vector>

#include "imgui.h"

namespace gui {

// A picture in the memory of the graphics card. Needs a current OpenGL context.
class Texture {
 public:
  Texture() = default;
  ~Texture();
  Texture(const Texture&) = delete;
  Texture& operator=(const Texture&) = delete;

  // The pixels are IM_COL32 values, from the top left.
  void Update(int width, int height, const std::vector<ImU32>& pixels);
  ImTextureRef ref() const {
    return ImTextureRef(static_cast<ImTextureID>(id_));
  }

 private:
  unsigned id_ = 0;
};

// Sets the viewport and clears the window.
void ClearScreen(int width, int height, const ImVec4& color);

// Writes the current frame as a BMP file.
bool SaveScreenshot(const char* path, int width, int height);

}  // namespace gui

#endif  // ITURHFPROP_GUI_TEXTURE_H_
