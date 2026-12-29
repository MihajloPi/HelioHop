// HelioHop - HF predictions in a window.
//
//   HelioHop [--data FOLDER] [--ini FILE] [--screenshot FILE.bmp]
//
// --data is the folder with the coefficient files. --ini is the settings file.
// --screenshot saves a picture of the window after the calculations and exits.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include "app.h"
#include "files.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "splash.h"
#include "texture.h"

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace {

namespace fs = std::filesystem;
using gui::FindData;
using gui::FindGroundMap;
using gui::FindSettings;
using gui::FindSpaceWeather;
using gui::ProgramFolder;

// The program that gets files dropped on the window
gui::App* drop_target = nullptr;

void DropFiles(GLFWwindow*, int count, const char** paths) {
  if (drop_target != nullptr && count > 0) drop_target->ImportGround(paths[0]);
}

// Adds the first font of the list that exists.
bool AddFont(std::initializer_list<const char*> files) {
  std::error_code error;
  for (const char* file : files) {
    if (fs::exists(file, error) &&
        ImGui::GetIO().Fonts->AddFontFromFileTTF(file) != nullptr) {
      return true;
    }
  }
  return false;
}

// Loads a font for reading, then one with a fixed width for some styles.
void LoadFonts() {
  if (!AddFont({"C:/Windows/Fonts/segoeui.ttf",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
                "/usr/share/fonts/TTF/DejaVuSans.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf"})) {
    ImGui::GetIO().Fonts->AddFontDefaultVector();
  }
  AddFont({"C:/Windows/Fonts/consola.ttf",
           "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
           "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono.ttf",
           "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
           "/System/Library/Fonts/Supplemental/Courier New.ttf"});
}

// Shows the window with the size that it had last time.
void ShowWindow(GLFWwindow* window, const gui::WindowSize& size, float scale) {
  int width = static_cast<int>(size.width * scale);
  int height = static_cast<int>(size.height * scale);
  int x = 0;
  int y = 0;
  int most_width = 0;
  int most_height = 0;
  glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &x, &y, &most_width,
                         &most_height);
  if (most_width > 0) width = std::min(width, most_width);
  if (most_height > 0) height = std::min(height, most_height);
  glfwSetWindowSize(window, width, height);
  if (size.maximized) glfwMaximizeWindow(window);
  // Start with the colour of the splash screen. Otherwise the window is white
  // until the first frame.
  for (int i = 0; i < 2; ++i) {
    glfwGetFramebufferSize(window, &width, &height);
    gui::ClearScreen(width, height, gui::Splash::kBackground);
    glfwSwapBuffers(window);
    if (i == 0) glfwShowWindow(window);
  }
}

gui::WindowSize GetSize(GLFWwindow* window, const gui::App& app, float scale) {
  gui::WindowSize size = app.window_size();
  if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return size;
  size.maximized = glfwGetWindowAttrib(window, GLFW_MAXIMIZED) != 0;
  // A maximised window keeps the size that it goes back to.
  if (size.maximized) return size;
  int width = 0;
  int height = 0;
  glfwGetWindowSize(window, &width, &height);
  size.width = std::round(width / scale);
  size.height = std::round(height / scale);
  return size;
}

// Returns whether the user wants to go on without the splash screen.
bool WantsToSkip(GLFWwindow* window) {
  for (const int key : {GLFW_KEY_ESCAPE, GLFW_KEY_ENTER, GLFW_KEY_SPACE}) {
    if (glfwGetKey(window, key) == GLFW_PRESS) return true;
  }
  return glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
}

int Fail(const std::string& message) {
  std::fprintf(stderr, "HelioHop: %s\n", message.c_str());
  return 1;
}

}  // namespace

int main(int argc, char* argv[]) {
  std::string data;
  std::string settings;
  std::string screenshot;
  for (int i = 1; i < argc; ++i) {
    const std::string option = argv[i];
    std::string* value = option == "--data"         ? &data
                         : option == "--ini"        ? &settings
                         : option == "--screenshot" ? &screenshot
                                                    : nullptr;
    if (value == nullptr || i + 1 == argc) {
      return Fail(
          "Usage: HelioHop [--data FOLDER] [--ini FILE] "
          "[--screenshot FILE.bmp]");
    }
    *value = argv[++i];
  }
  const fs::path folder = ProgramFolder(argv[0]);
  if (data.empty()) {
    data = FindData(folder);
  } else if (data.back() != '/' && data.back() != '\\') {
    data += '/';
  }
  if (settings.empty() && screenshot.empty()) settings = FindSettings(folder);

  glfwSetErrorCallback([](int code, const char* text) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, text);
  });
  if (!glfwInit()) return Fail("Can't start the window system.");
#if defined(__APPLE__)
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  // The desktop finds the icon with these names.
  glfwWindowHintString(GLFW_WAYLAND_APP_ID, "heliohop");
  glfwWindowHintString(GLFW_X11_CLASS_NAME, "heliohop");
  glfwWindowHintString(GLFW_X11_INSTANCE_NAME, "heliohop");
  // It is shown when its size is known from the settings.
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
  const float scale =
      screenshot.empty()
          ? ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor())
          : 1.0f;
  GLFWwindow* window = glfwCreateWindow(static_cast<int>(1500 * scale),
                                        static_cast<int>(900 * scale),
                                        "HelioHop", nullptr, nullptr);
  if (window == nullptr) {
    glfwTerminate();
    return Fail("Can't open a window with OpenGL 3.2.");
  }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
  if (screenshot.empty()) {
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
  }
  io.IniFilename = settings.empty() ? nullptr : settings.c_str();
  LoadFonts();

  int result = 0;
  {
    gui::App app(data, FindGroundMap(settings), FindSpaceWeather(settings));
    drop_target = &app;
    glfwSetDropCallback(window, DropFiles);
    app.RegisterSettings();
    if (!settings.empty()) ImGui::LoadIniSettingsFromDisk(settings.c_str());
    app.ApplyStyle(scale);
    if (screenshot.empty()) ShowWindow(window, app.window_size(), scale);
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 150");

    std::unique_ptr<gui::Splash> splash;
    if (screenshot.empty()) splash = std::make_unique<gui::Splash>();
    int still_frames = 0;
    while (!glfwWindowShouldClose(window)) {
      // Without a calculation, wait for the user.
      if (app.Busy() || splash != nullptr || !screenshot.empty()) {
        glfwWaitEventsTimeout(1.0 / 60.0);
      } else {
        glfwWaitEventsTimeout(.25);
      }
      ImGui_ImplOpenGL3_NewFrame();
      ImGui_ImplGlfw_NewFrame();
      if (splash != nullptr) {
        // Clicks and keys are for the splash screen, not for the windows below.
        io.ClearEventsQueue();
        if (WantsToSkip(window)) splash->Skip();
      }
      ImGui::NewFrame();
      app.DrawFrame();
      if (splash != nullptr) {
        splash->Draw(scale);
        if (!splash->visible()) splash.reset();
      }
      if (screenshot.empty()) app.set_window_size(GetSize(window, app, scale));
      ImGui::Render();
      int width = 0;
      int height = 0;
      glfwGetFramebufferSize(window, &width, &height);
      gui::ClearScreen(width, height,
                       ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
      ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
      if (!screenshot.empty()) {
        still_frames = app.Busy() ? 0 : still_frames + 1;
        if (still_frames == 5) {
          if (!gui::SaveScreenshot(screenshot.c_str(), width, height)) {
            result = Fail("Can't write " + screenshot);
          }
          break;
        }
      }
      if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(window);
      }
      glfwSwapBuffers(window);
    }
    if (io.IniFilename != nullptr && screenshot.empty()) {
      ImGui::SaveIniSettingsToDisk(io.IniFilename);
    }
    io.IniFilename = nullptr;
    drop_target = nullptr;
  }
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwDestroyWindow(window);
  glfwTerminate();
  return result;
}
