#ifndef ITURHFPROP_GUI_APP_H_
#define ITURHFPROP_GUI_APP_H_

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "engine.h"
#include "ground.h"
#include "imgui.h"
#include "map_view.h"
#include "metric.h"
#include "theme.h"

struct ImGuiContext;
struct ImGuiSettingsHandler;
struct ImGuiTextBuffer;

namespace gui {

enum class BandSet { kAmateur, kBroadcast, kOwn };

// Everything that the user can choose. Saved in the settings file.
struct Options {
  Circuit circuit;
  std::string tx_text = "JN36bf";
  std::string rx_text = "IO91wm";
  GroundKind tx_ground = GroundKind::kAverage;
  GroundKind rx_ground = GroundKind::kAverage;
  double mhz = 14.2;
  int hour = 12;  // UTC
  Metric metric = Metric::kReliability;
  int theme = 0;
  int palette = -1;  // -1 is the palette of the theme.
  bool effects = true;
  BandSet band_set = BandSet::kAmateur;
  std::string own_mhz = "5.0, 9.65, 27.205";
  MapCamera camera;
};

// The size of the program's window, without the scale of the monitor. Saved in
// the settings file.
struct WindowSize {
  float width = 1500.0f;
  float height = 900.0f;
  bool maximized = false;
};

// The windows of the program and their connection to the calculations.
class App {
 public:
  // `ground_path` is where the program keeps ITU's map of the ground. It can be
  // empty.
  App(std::string data_folder, std::string ground_path);

  // Call after ImGui::CreateContext() and before the first frame.
  void RegisterSettings();
  void ApplyStyle(float scale);
  void DrawFrame();

  // Imports ITU's map of the ground, for example a file dropped on the window.
  void ImportGround(const std::string& path);

  const WindowSize& window_size() const { return window_size_; }
  void set_window_size(const WindowSize& size);

  // Says if a calculation is running or about to start.
  bool Busy() const;

 private:
  enum Window { kSettings, kMap, kChart, kBands, kDay, kDetails, kWindows };

  static const char* WindowName(int window);
  const Theme& theme() const { return GetTheme(options_.theme); }
  ColorSet Colors() const;
  void DrawMenu();
  void BuildLayout(ImGuiID dockspace);
  // Keeps the proportions of the windows when the size of the program changes.
  void ScaleLayout(ImGuiID dockspace);
  void DrawSettings();
  void DrawStation(const char* label, std::string* text, Place* place,
                   AntennaChoice* antenna, GroundKind* ground);
  void DrawGroundMap();
  // Finds the ground of an antenna at its place.
  void UpdateGround(const Place& place, GroundKind kind, bool tx,
                    AntennaChoice* antenna);
  void DrawMap();
  void DrawChart();
  void DrawBands();
  void DrawDay();
  void DrawDetails();
  void Calculate();
  // The bands of the table, with their names
  std::vector<std::pair<std::string, double>> Bands() const;
  void CopyBands() const;

  static void* OpenSettings(ImGuiContext*, ImGuiSettingsHandler*,
                            const char* name);
  static void ReadSetting(ImGuiContext*, ImGuiSettingsHandler* handler, void*,
                          const char* line);
  static void WriteSettings(ImGuiContext*, ImGuiSettingsHandler* handler,
                            ImGuiTextBuffer* out);

  Options options_;
  Engine engine_;
  MapView map_view_;
  float scale_ = 1.0f;
  bool open_[kWindows] = {true, true, true, true, true, true};
  bool reset_layout_ = false;
  bool style_changed_ = false;
  bool playing_ = false;

  // What the calculations in progress or the last ones are for
  bool path_asked_ = false;
  Circuit path_circuit_;
  std::vector<double> path_bands_;
  bool map_asked_ = false;
  Circuit map_circuit_;
  double map_mhz_ = 0.0;
  int map_hour_ = 0;
  bool details_asked_ = false;
  Circuit details_circuit_;
  double details_mhz_ = 0.0;
  int details_hour_ = 0;
  Details details_;
  Day day_;
  WindowSize window_size_;
  GroundMapStore ground_maps_;
  bool show_ground_map_ = false;
  std::string ground_file_;
  // The last search in ITU's map for each station
  struct FoundGround {
    std::shared_ptr<const GroundMap> map;
    Place place;
    std::optional<double> conductivity;  // Nothing at sea
  };
  FoundGround found_ground_[2];
  ImVec2 layout_size_;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_APP_H_
