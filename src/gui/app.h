#ifndef ITURHFPROP_GUI_APP_H_
#define ITURHFPROP_GUI_APP_H_

#include <array>
#include <map>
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
#include "profile_view.h"
#include "sky.h"
#include "space_weather.h"
#include "theme.h"

struct ImGuiContext;
struct ImGuiSettingsHandler;
struct ImGuiTextBuffer;

namespace gui {

// Everything that the user can choose. Saved in the settings file.
struct Options {
  Circuit circuit;
  std::string tx_text = "JN36bf";
  std::string rx_text = "IO91wm";
  GroundKind tx_ground = GroundKind::kAverage;
  GroundKind rx_ground = GroundKind::kAverage;
  std::vector<double> bands = {7.1, 14.2, 21.25};  // MHz, in order
  double mhz = 14.2;                               // The one on the map
  // The time, UTC. The month and year of `circuit` follow the day.
  int day = ToDays({2027, 0, 15});  // See sky.h
  int minute = 720;
  bool local_time = false;  // Show and enter the time of this computer.
  bool noaa = true;         // The sunspot number comes from NOAA.
  // The animation: the time between two pictures, the start and the end
  int step = 60;                  // Minutes
  int start = day * kDayMinutes;  // As in sky.h
  int stop = start + kDayMinutes - 1;
  int speed = 1;
  Metric metric = Metric::kReliability;
  int theme = 0;
  int palette = -1;  // -1 is the palette of the theme.
  bool effects = true;
  MapCamera camera;
  // The vertical profile
  ProfileRays rays = ProfileRays::kBands;
  bool slice_to_receiver = true;
  std::string slice_text = "QF56od";
  Place slice = {-33.8542, 151.2083};  // The place of `slice_text`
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
  // `ground_path` is where the program keeps ITU's map of the ground, and
  // `noaa_folder` is for the files from NOAA. They can be empty.
  App(std::string data_folder, std::string ground_path,
      std::string noaa_folder);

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
  enum Window {
    kSettings,
    kMap,
    kChart,
    kBands,
    kDay,
    kDetails,
    kProfile,
    kWindows
  };

  static const char* WindowName(int window);
  const Theme& theme() const { return GetTheme(options_.theme); }
  ColorSet Colors() const;
  void DrawMenu();
  void BuildLayout(ImGuiID dockspace);
  // Keeps the proportions of the windows when the size of the program changes.
  void ScaleLayout(ImGuiID dockspace);
  // The bar at the bottom, for the time and the animation
  void DrawTimeBar();
  // Goes to the next picture of the animation when this one is ready.
  void Animate();
  // The chosen time in minutes, as in sky.h
  int Now() const { return options_.day * kDayMinutes + options_.minute; }
  void SetTime(int time);
  // Chooses an hour UTC on the day that is shown.
  void SetHour(int hour);
  // Goes to another day. The animation follows if the day isn't part of it.
  void SetDay(int time);
  // Sets the month, the year and the sunspot number of the circuit.
  void UpdateDate();
  // The sunspot number for a month (year * 12 + month), on the scale of P.533
  int SpotsFor(int month) const;

  // The program calculates in UTC. These change to and from the time that the
  // user sees, which can be local.
  int ZoneOffset(int time) const {
    return options_.local_time ? LocalOffset(time) : 0;
  }
  int ToShown(int time) const { return time + ZoneOffset(time); }
  int FromShown(int shown) const {
    return shown - ZoneOffset(shown - ZoneOffset(shown));
  }
  const char* ZoneName() const {
    return options_.local_time ? "local time" : "UTC";
  }
  // The charts start at midnight of the shown time. These are the hour UTC of a
  // column, the reverse for a minute of the day, and the time of an hour UTC.
  int ColumnHour(int column) const;
  double ColumnOf(int minute) const;
  std::string ShownMinute(int minute) const;
  std::string ColumnLabel(int column) const;
  int NearestHour() const { return (options_.minute + 30) / 60 % kHours; }

  void DrawSettings();
  void DrawDate();
  void DrawSpots();
  // A box for a time of the day. Returns true after a change of `time`.
  bool InputTime(const char* id, std::string* written, int* time);
  void DrawBandChoice();
  // Draws a button for each band, `columns` in a row.
  void DrawBandButtons(const char* id, const std::vector<double>& bands);
  bool IsChosen(double mhz) const;
  void AddBand(double mhz);
  void RemoveBand(double mhz);
  // The rows for a location and an antenna
  void DrawLocation(std::string* text, Place* place);
  void DrawAntenna(AntennaChoice* antenna);
  void DrawGround(const AntennaChoice& antenna, GroundKind* ground);
  void DrawGroundMap();
  // Finds the ground of an antenna at its place.
  void UpdateGround(const Place& place, GroundKind kind, bool tx,
                    AntennaChoice* antenna);
  void DrawMap();
  void DrawChart();
  void DrawBands();
  void DrawDay();
  void DrawDetails();
  void DrawProfile();
  // The circuit whose receiver is the end of the vertical profile
  Circuit SliceCircuit() const;
  bool ProfileIsOld() const;
  void Calculate();
  // The maps of the hours around the chosen time
  void UpdateMap();
  // The hours whose maps are needed, by month (year * 12 + month): for the
  // chosen time or, while playing, for every picture of the animation.
  using Hours = std::array<bool, kHours>;
  std::map<int, Hours> NeededMaps() const;
  // True when the map of this hour is ready, or can't be calculated.
  bool MapIsDone(int month, int hour) const;
  // True while nothing can be shown on the map, because maps are missing.
  bool WaitsForMaps() const;
  // Shows the progress of the maps in the middle of a rectangle.
  void DrawWaiting(ImVec2 origin, ImVec2 size) const;
  // The chosen bands, and the frequency on the map if it isn't one of them
  std::vector<double> ProfileBands() const;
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
  ProfileView profile_view_;
  float scale_ = 1.0f;
  bool open_[kWindows] = {true, true, true, true, true, true, true};
  bool reset_layout_ = false;
  bool style_changed_ = false;
  bool visible_[kWindows] = {true, true, true, true, true, true, true};
  bool playing_ = false;
  double next_picture_ = 0.0;  // When the animation goes on, in seconds
  std::string new_bands_;      // What the user writes in the settings
  std::string wrong_bands_;    // The same text, if it has no frequency
  std::string time_text_;
  std::string start_text_;
  std::string stop_text_;
  bool old_own_list_ = false;  // Only while reading old settings
  bool own_signal_ = false;    // The user enters the bandwidth and the SNR.

  // What the calculations in progress or the last ones are for
  bool path_asked_ = false;
  Circuit path_circuit_;
  std::vector<double> path_bands_;
  bool map_asked_ = false;
  Circuit map_circuit_;
  double map_mhz_ = 0.0;
  struct MonthMaps {
    int ssn = 0;
    std::array<std::shared_ptr<const MapResult>, kHours> maps;
    Hours tried = {};
  };
  std::map<int, MonthMaps> month_maps_;  // By year * 12 + month
  int running_month_ = 0;                // Of the last map that was started
  int running_hour_ = -1;
  std::shared_ptr<const MapResult> shown_map_;
  std::optional<int> shown_time_;  // Of `shown_map_`
  bool map_ready_ = false;
  bool profile_asked_ = false;
  Circuit profile_circuit_;
  double profile_mhz_ = 0.0;
  int profile_minute_ = 0;
  std::vector<double> profile_bands_;
  bool show_profile_ = false;  // Bring its window to the front.
  bool details_asked_ = false;
  Circuit details_circuit_;
  double details_mhz_ = 0.0;
  int details_minute_ = 0;
  Details details_;
  Day day_;
  Place centred_tx_;  // The azimuthal maps follow the transmitter.
  WindowSize window_size_;
  GroundMapStore ground_maps_;
  bool show_ground_map_ = false;
  SpaceWeatherStore space_weather_;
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
