#include "splash.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "imgui.h"
#include "p533.h"
#include "splash_picture.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#define STBI_ONLY_JPEG
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4505)  // Unused function
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace gui {
namespace {

constexpr double kSeconds = 3;
constexpr double kFadeIn = .35;
constexpr double kFadeOut = .4;

}  // namespace

Splash::Splash() {
  int width = 0;
  int height = 0;
  int channels = 0;
  stbi_uc* data = stbi_load_from_memory(kSplashPicture, sizeof(kSplashPicture),
                                        &width, &height, &channels, 4);
  if (data == nullptr) return;
  std::vector<ImU32> pixels(static_cast<size_t>(width) * height);
  std::memcpy(pixels.data(), data, pixels.size() * sizeof(ImU32));
  stbi_image_free(data);
  picture_.Update(width, height, pixels);
  visible_ = true;
}

void Splash::Skip() {
  // Not before the first frame. The picture still fades out.
  if (start_ >= 0) end_ = std::min(end_, ImGui::GetTime() + kFadeOut);
}

void Splash::Draw(float scale) {
  if (!visible_) return;
  const double now = ImGui::GetTime();
  if (start_ < 0) {
    start_ = now;
    end_ = now + kSeconds;
  }
  if (now >= end_) {
    visible_ = false;
    return;
  }
  const float in = std::min(1.0f, static_cast<float>((now - start_) / kFadeIn));
  const float out = std::min(1.0f, static_cast<float>((end_ - now) / kFadeOut));
  const auto alpha = [](float value) { return static_cast<int>(255 * value); };

  const ImGuiViewport* view = ImGui::GetMainViewport();
  ImDrawList* draw = ImGui::GetForegroundDrawList();
  const ImVec2 bottom(view->Pos.x + view->Size.x, view->Pos.y + view->Size.y);
  ImVec4 background = kBackground;
  background.w = out;
  draw->AddRectFilled(view->Pos, bottom, ImGui::GetColorU32(background));

  const float size =
      std::min(460 * scale, std::min(view->Size.x, view->Size.y) * .75f);
  const ImVec2 middle = view->GetCenter();
  const float top = middle.y - size * .55f;
  draw->AddImageRounded(picture_.ref(), ImVec2(middle.x - size / 2, top),
                        ImVec2(middle.x + size / 2, top + size), ImVec2(0, 0),
                        ImVec2(1, 1), IM_COL32(255, 255, 255, alpha(in * out)),
                        size * .24f);

  const ImU32 ink = IM_COL32(190, 205, 235, alpha(in * out));
  float y = top + size + 14 * scale;
  const auto line = [&](const char* text) {
    const ImVec2 extent = ImGui::CalcTextSize(text);
    draw->AddText(ImVec2(middle.x - extent.x / 2, y), ink, text);
    y += extent.y * 1.3f;
  };
  line("Shortwave radio predictions by ITU-R P.533");
  line(P533Version());
}

}  // namespace gui
