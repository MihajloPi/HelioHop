#include "texture.h"

#include <cstdio>
#include <utility>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#if defined(_WIN32)
#define GUI_GL_CALL __stdcall
#else
#define GUI_GL_CALL
#endif

namespace gui {
namespace {

// The few OpenGL functions and constants that this file needs, so that the
// program doesn't depend on OpenGL headers.
constexpr unsigned kTexture2D = 0x0DE1;
constexpr unsigned kRgba = 0x1908;
constexpr unsigned kUnsignedByte = 0x1401;
constexpr unsigned kMagFilter = 0x2800;
constexpr unsigned kMinFilter = 0x2801;
constexpr int kLinear = 0x2601;
constexpr unsigned kColorBufferBit = 0x4000;
constexpr unsigned kPackAlignment = 0x0D05;

struct OpenGl {
  void(GUI_GL_CALL* gen_textures)(int, unsigned*);
  void(GUI_GL_CALL* delete_textures)(int, const unsigned*);
  void(GUI_GL_CALL* bind_texture)(unsigned, unsigned);
  void(GUI_GL_CALL* tex_parameter)(unsigned, unsigned, int);
  void(GUI_GL_CALL* tex_image)(unsigned, int, int, int, int, int, unsigned,
                               unsigned, const void*);
  void(GUI_GL_CALL* viewport)(int, int, int, int);
  void(GUI_GL_CALL* clear_color)(float, float, float, float);
  void(GUI_GL_CALL* clear)(unsigned);
  void(GUI_GL_CALL* pixel_store)(unsigned, int);
  void(GUI_GL_CALL* read_pixels)(int, int, int, int, unsigned, unsigned, void*);
};

template <typename Function>
void Find(const char* name, Function* function) {
  *function = reinterpret_cast<Function>(glfwGetProcAddress(name));
}

const OpenGl& Gl() {
  static const OpenGl gl = [] {
    OpenGl result;
    Find("glGenTextures", &result.gen_textures);
    Find("glDeleteTextures", &result.delete_textures);
    Find("glBindTexture", &result.bind_texture);
    Find("glTexParameteri", &result.tex_parameter);
    Find("glTexImage2D", &result.tex_image);
    Find("glViewport", &result.viewport);
    Find("glClearColor", &result.clear_color);
    Find("glClear", &result.clear);
    Find("glPixelStorei", &result.pixel_store);
    Find("glReadPixels", &result.read_pixels);
    return result;
  }();
  return gl;
}

}  // namespace

Texture::~Texture() {
  if (id_ != 0) Gl().delete_textures(1, &id_);
}

void Texture::Update(int width, int height, const std::vector<ImU32>& pixels) {
  if (id_ == 0) Gl().gen_textures(1, &id_);
  Gl().bind_texture(kTexture2D, id_);
  Gl().tex_parameter(kTexture2D, kMinFilter, kLinear);
  Gl().tex_parameter(kTexture2D, kMagFilter, kLinear);
  Gl().tex_image(kTexture2D, 0, kRgba, width, height, 0, kRgba, kUnsignedByte,
                 pixels.data());
}

void ClearScreen(int width, int height, const ImVec4& color) {
  Gl().viewport(0, 0, width, height);
  Gl().clear_color(color.x, color.y, color.z, 1.0f);
  Gl().clear(kColorBufferBit);
}

bool SaveScreenshot(const char* path, int width, int height) {
  std::vector<std::uint8_t> pixels(static_cast<size_t>(width) * height * 4);
  Gl().pixel_store(kPackAlignment, 1);
  Gl().read_pixels(0, 0, width, height, kRgba, kUnsignedByte, pixels.data());
  // A BMP file also starts with the bottom row.
  for (size_t i = 0; i < pixels.size(); i += 4) {
    std::swap(pixels[i], pixels[i + 2]);
  }
  std::uint8_t header[54] = {'B', 'M'};
  const auto put = [&header](int at, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
      header[at + i] = static_cast<std::uint8_t>(value >> (8 * i));
    }
  };
  put(2, static_cast<std::uint32_t>(sizeof(header) + pixels.size()));
  put(10, sizeof(header));
  put(14, 40);
  put(18, static_cast<std::uint32_t>(width));
  put(22, static_cast<std::uint32_t>(height));
  put(26, 1 | 32 << 16);  // Planes and bits per pixel
  put(34, static_cast<std::uint32_t>(pixels.size()));
  std::FILE* file = std::fopen(path, "wb");
  if (file == nullptr) return false;
  const bool ok =
      std::fwrite(header, sizeof(header), 1, file) == 1 &&
      std::fwrite(pixels.data(), 1, pixels.size(), file) == pixels.size();
  return std::fclose(file) == 0 && ok;
}

}  // namespace gui
