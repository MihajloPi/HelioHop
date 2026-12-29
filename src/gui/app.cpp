#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <utility>

#include "common.h"
#include "imgui_internal.h"
#include "imgui_stdlib.h"

namespace gui {
namespace {

constexpr const char* kMonths[] = {
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"};

struct Band {
  const char* name;
  double mhz;
};
constexpr Band kAmateur[] = {{"160 m", 1.85}, {"80 m", 3.7},   {"60 m", 5.36},
                             {"40 m", 7.1},   {"30 m", 10.12}, {"20 m", 14.2},
                             {"17 m", 18.13}, {"15 m", 21.25}, {"12 m", 24.95},
                             {"10 m", 28.5}};
constexpr Band kBroadcast[] = {
    {"120 m", 2.4},  {"90 m", 3.3},   {"75 m", 3.975}, {"60 m", 4.9},
    {"49 m", 6.05},  {"41 m", 7.325}, {"31 m", 9.65},  {"25 m", 11.85},
    {"22 m", 13.72}, {"19 m", 15.45}, {"16 m", 17.69}, {"15 m", 18.96},
    {"13 m", 21.65}, {"11 m", 25.88}};

struct SignalMode {
  const char* name;
  double bandwidth;  // Hz
  double snr;        // dB in that bandwidth
};
constexpr SignalMode kSignalModes[] = {{"SSB", 2700, 10},
                                       {"CW", 500, -3},
                                       {"RTTY", 500, 2},
                                       {"FT8", 2500, -20},
                                       {"AM broadcast", 9000, 20}};

struct Noise {
  const char* name;
  double value;
};
constexpr Noise kNoises[] = {{"City", kCity},   {"Residential", kResidential},
                             {"Rural", kRural}, {"Quiet rural", kQuietRural},
                             {"Quiet", kQuiet}, {"Noisy", kNoisy}};

constexpr const char* kAntennaNames[kAntennaKinds] = {
    "Dipole", "3-element Yagi (dipole below 14 MHz)", "Quarter-wave vertical",
    "Isotropic, 0 dBi", "Type 13 file"};

constexpr int kSteps[] = {60, 30, 15, 10, 5, 1};  // Minutes
constexpr const char* kStepNames[] = {"1 hour",     "30 minutes", "15 minutes",
                                      "10 minutes", "5 minutes",  "1 minute"};
constexpr const char* kSpeedNames[] = {"Slow", "Normal", "Fast"};
constexpr double kPause[] = {.8, .3, .07};  // Seconds between two pictures

std::string BandName(double mhz) {
  for (const Band& band : kAmateur) {
    if (band.mhz == mhz) return band.name;
  }
  for (const Band& band : kBroadcast) {
    if (band.mhz == mhz) return std::string("BC ") + band.name;
  }
  char name[32];
  std::snprintf(name, sizeof(name), "%g MHz", mhz);
  return name;
}

bool HasOwnName(double mhz) {
  const auto same = [mhz](const Band& band) { return band.mhz == mhz; };
  return std::any_of(std::begin(kAmateur), std::end(kAmateur), same) ||
         std::any_of(std::begin(kBroadcast), std::end(kBroadcast), same);
}

std::string FormatTime(int minute) {
  char text[16];
  std::snprintf(text, sizeof(text), "%02d:%02d", minute / 60, minute % 60);
  return text;
}

// Reads 18:30, 1830 or 18, up to 24:00.
std::optional<int> ParseTime(const std::string& text) {
  int hour = 0;
  int minute = 0;
  if (text.find(':') != std::string::npos) {
    if (std::sscanf(text.c_str(), "%d:%d", &hour, &minute) != 2) return {};
  } else {
    if (std::sscanf(text.c_str(), "%d", &hour) != 1) return {};
    if (hour > 24) {
      minute = hour % 100;
      hour /= 100;
    }
  }
  const int result = hour * 60 + minute;
  if (hour < 0 || minute < 0 || minute > 59 || result > kDayMinutes) return {};
  return result;
}

// Forms have the names on the left and the fields on the right.
bool BeginForm(const char* id) {
  if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingFixedFit)) return false;
  ImGui::TableSetupColumn("name", ImGuiTableColumnFlags_WidthFixed,
                          ImGui::GetFontSize() * 6.2f);
  ImGui::TableSetupColumn("field", ImGuiTableColumnFlags_WidthStretch);
  return true;
}

void FormRow(const char* name) {
  ImGui::TableNextRow();
  ImGui::TableNextColumn();
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(name);
  ImGui::TableNextColumn();
  ImGui::SetNextItemWidth(-1.0f);
}

std::vector<double> ParseFrequencies(const std::string& text) {
  std::vector<double> result;
  const char* at = text.c_str();
  while (*at != '\0') {
    char* end = nullptr;
    const double mhz = std::strtod(at, &end);
    if (end == at) {
      ++at;
      continue;
    }
    if (mhz >= 1.6 && mhz <= 30.0 && result.size() < 30) result.push_back(mhz);
    at = end;
  }
  return result;
}

// A number box that keeps its value within the limits of P533.
bool InputNumber(const char* label, double* value, double low, double high,
                 const char* format) {
  double edited = *value;
  ImGui::InputDouble(label, &edited, 0.0, 0.0, format);
  if (!ImGui::IsItemDeactivatedAfterEdit()) return false;
  // Written this way, "nan" also becomes the lower limit.
  *value = edited >= low ? std::min(edited, high) : low;
  return true;
}

ImU32 Muted(float alpha) { return ImGui::GetColorU32(ImGuiCol_Text, alpha); }

}  // namespace

App::App(std::string data_folder, std::string ground_path)
    : engine_(data_folder),
      ground_maps_(std::move(ground_path),
                   data_folder.empty()
                       ? ""
                       : data_folder + "GroundConductivity/gc_mf.json") {
  if (const auto place = ParsePlace(options_.tx_text)) {
    options_.circuit.tx = *place;
  }
  if (const auto place = ParsePlace(options_.rx_text)) {
    options_.circuit.rx = *place;
  }
}

const char* App::WindowName(int window) {
  constexpr const char* kNames[kWindows] = {
      "Settings", "Map",     "Frequency and hour", "Bands",
      "Hours",    "Details", "Vertical profile"};
  return kNames[window];
}

// ---- Style and settings
// ------------------------------------------------------

void App::ApplyStyle(float scale) {
  scale_ = scale;
  ImGuiStyle& style = ImGui::GetStyle();
  style = ImGuiStyle();
  ApplyTheme(theme(), &style);
  style.ScaleAllSizes(scale);
  style.FontScaleDpi = scale;
  // Within a frame, Dear ImGui puts the old size back unless this is set.
  style._NextFrameFontSizeBase = style.FontSizeBase;
  // The first font is for reading, the second has a fixed width.
  ImGuiIO& io = ImGui::GetIO();
  const int font_index = theme().mono && io.Fonts->Fonts.Size > 1 ? 1 : 0;
  if (io.Fonts->Fonts.Size > 0) io.FontDefault = io.Fonts->Fonts[font_index];
}

ColorSet App::Colors() const {
  return {options_.palette < 0 ? theme().palette : options_.palette,
          theme().modes};
}

void* App::OpenSettings(ImGuiContext*, ImGuiSettingsHandler*, const char*) {
  return reinterpret_cast<void*>(1);  // There is only one entry.
}

void App::ReadSetting(ImGuiContext*, ImGuiSettingsHandler* handler, void*,
                      const char* line) {
  App* app = static_cast<App*>(handler->UserData);
  Options& o = app->options_;
  Circuit& c = o.circuit;
  const char* equals = std::strchr(line, '=');
  if (equals == nullptr) return;
  const std::string key(line, equals);
  const std::string text = equals + 1;
  const double number = std::strtod(text.c_str(), nullptr);
  const auto within = [&](double low, double high) {
    return number >= low ? std::min(number, high) : low;
  };
  const auto whole = [&](int high) {
    return static_cast<int>(within(0, high));
  };
  const auto antenna = [&](const std::string& name, AntennaChoice* choice) {
    if (key == name + "_antenna") {
      choice->kind = static_cast<AntennaKind>(whole(kAntennaKinds - 1));
    } else if (key == name + "_height") {
      choice->height = within(1, 200);
    } else if (key == name + "_file") {
      choice->file = text;
    }
  };
  antenna("tx", &c.tx_antenna);
  antenna("rx", &c.rx_antenna);
  if (key == "tx") {
    if (const auto place = ParsePlace(text)) {
      o.tx_text = text;
      c.tx = *place;
    }
  } else if (key == "rx") {
    if (const auto place = ParsePlace(text)) {
      o.rx_text = text;
      c.rx = *place;
    }
  } else if (key == "tx_ground") {
    o.tx_ground = static_cast<GroundKind>(whole(kGroundKinds - 1));
  } else if (key == "rx_ground") {
    o.rx_ground = static_cast<GroundKind>(whole(kGroundKinds - 1));
  } else if (key == "year") {
    c.year = static_cast<int>(within(1900, 2100));
  } else if (key == "month") {
    c.month = whole(11);
  } else if (key == "ssn") {
    c.ssn = static_cast<int>(within(1, 311));
  } else if (key == "watts") {
    c.watts = within(1, 1e6);
  } else if (key == "bandwidth") {
    c.bandwidth = within(1, 1e5);
  } else if (key == "snr") {
    c.snr_needed = within(-30, 100);
  } else if (key == "noise") {
    c.noise = whole(5);
  } else if (key == "long_path") {
    c.long_path = number != 0.0;
  } else if (key == "tx_turns") {
    c.tx_turns = number != 0.0;
  } else if (key == "tx_heading") {
    c.tx_heading = within(0, 360);
  } else if (key == "mhz") {
    o.mhz = within(1.6, 30);
  } else if (key == "hour") {  // Up to 14.3-yt1gs.2
    o.minute = whole(23) * 60;
  } else if (key == "minute") {
    o.minute = whole(kDayMinutes - 1);
  } else if (key == "step") {
    o.step = kSteps[0];
    for (const int step : kSteps) {
      if (number == step) o.step = step;
    }
  } else if (key == "from") {
    o.from = whole(kDayMinutes - 1);
  } else if (key == "to") {
    o.to = whole(kDayMinutes);
  } else if (key == "speed") {
    o.speed = whole(2);
  } else if (key == "metric") {
    o.metric = static_cast<Metric>(whole(kMetrics - 1));
  } else if (key == "style") {
    o.theme = whole(kThemes - 1);
  } else if (key == "scale") {
    o.palette = static_cast<int>(within(-1, kPalettes - 1));
  } else if (key == "effects") {
    o.effects = number != 0.0;
  } else if (key == "band_set") {  // Up to 14.3-yt1gs.2
    app->old_own_list_ = number == 2.0;
  } else if (key == "bands" || (key == "own_mhz" && app->old_own_list_)) {
    if (const auto bands = ParseFrequencies(text); !bands.empty()) {
      o.bands = bands;
      std::sort(o.bands.begin(), o.bands.end());
    }
  } else if (key == "globe") {  // Up to 14.3-yt1gs.2
    if (number != 0.0) o.camera.kind = MapKind::kGlobe;
  } else if (key == "projection") {
    o.camera.kind = static_cast<MapKind>(whole(kMapKinds - 1));
  } else if (key == "profile_rays") {
    o.rays = number != 0.0 ? ProfileRays::kAngles : ProfileRays::kBands;
  } else if (key == "slice_to_receiver") {
    o.slice_to_receiver = number != 0.0;
  } else if (key == "slice") {
    if (const auto place = ParsePlace(text)) {
      o.slice_text = text;
      o.slice = *place;
    }
  } else if (key == "map_lat") {
    o.camera.lat = within(-90, 90);
  } else if (key == "map_lng") {
    o.camera.lng = within(-180, 180);
  } else if (key == "map_zoom") {
    o.camera.zoom = within(1, 40);
  } else if (key == "window_width") {
    app->window_size_.width = static_cast<float>(within(400, 10000));
  } else if (key == "window_height") {
    app->window_size_.height = static_cast<float>(within(300, 10000));
  } else if (key == "maximized") {
    app->window_size_.maximized = number != 0.0;
  } else if (key == "windows") {
    for (int i = 0; i < kWindows && i < static_cast<int>(text.size()); ++i) {
      app->open_[i] = text[i] != '0';
    }
  }
}

void App::WriteSettings(ImGuiContext*, ImGuiSettingsHandler* handler,
                        ImGuiTextBuffer* out) {
  const App* app = static_cast<const App*>(handler->UserData);
  const Options& o = app->options_;
  const Circuit& c = o.circuit;
  out->appendf("[%s][Options]\n", handler->TypeName);
  // Text that isn't a place yet is not worth saving.
  out->appendf("tx=%.5f, %.5f\n", c.tx.lat, c.tx.lng);
  if (ParsePlace(o.tx_text)) out->appendf("tx=%s\n", o.tx_text.c_str());
  out->appendf("rx=%.5f, %.5f\n", c.rx.lat, c.rx.lng);
  if (ParsePlace(o.rx_text)) out->appendf("rx=%s\n", o.rx_text.c_str());
  const auto antenna = [out](const char* name, const AntennaChoice& choice) {
    out->appendf("%s_antenna=%d\n%s_height=%g\n%s_file=%s\n", name,
                 static_cast<int>(choice.kind), name, choice.height, name,
                 choice.file.c_str());
  };
  antenna("tx", c.tx_antenna);
  antenna("rx", c.rx_antenna);
  out->appendf("tx_ground=%d\nrx_ground=%d\n", static_cast<int>(o.tx_ground),
               static_cast<int>(o.rx_ground));
  out->appendf("year=%d\nmonth=%d\nssn=%d\nwatts=%g\nbandwidth=%g\nsnr=%g\n",
               c.year, c.month, c.ssn, c.watts, c.bandwidth, c.snr_needed);
  out->appendf("noise=%g\nlong_path=%d\ntx_turns=%d\ntx_heading=%g\n", c.noise,
               c.long_path, c.tx_turns, c.tx_heading);
  out->appendf("mhz=%g\nminute=%d\nmetric=%d\nstyle=%d\nscale=%d\neffects=%d\n",
               o.mhz, o.minute, static_cast<int>(o.metric), o.theme, o.palette,
               o.effects);
  out->appendf("step=%d\nfrom=%d\nto=%d\nspeed=%d\nprojection=%d\nbands=",
               o.step, o.from, o.to, o.speed, static_cast<int>(o.camera.kind));
  for (const double mhz : o.bands) out->appendf("%g, ", mhz);
  out->append("\n");
  out->appendf("profile_rays=%d\nslice_to_receiver=%d\n",
               static_cast<int>(o.rays), o.slice_to_receiver);
  if (ParsePlace(o.slice_text)) {
    out->appendf("slice=%s\n", o.slice_text.c_str());
  }
  out->appendf("window_width=%.0f\nwindow_height=%.0f\nmaximized=%d\n",
               app->window_size_.width, app->window_size_.height,
               app->window_size_.maximized);
  out->appendf("map_lat=%.3f\nmap_lng=%.3f\nmap_zoom=%.3f\nwindows=",
               o.camera.lat, o.camera.lng, o.camera.zoom);
  for (const bool open : app->open_) out->append(open ? "1" : "0");
  out->append("\n\n");
}

void App::RegisterSettings() {
  ImGuiSettingsHandler handler;
  // The first name of the program, so that old settings still work
  handler.TypeName = "ITURHFProp";
  handler.TypeHash = ImHashStr(handler.TypeName);
  handler.ReadOpenFn = OpenSettings;
  handler.ReadLineFn = ReadSetting;
  handler.WriteAllFn = WriteSettings;
  handler.UserData = this;
  ImGui::AddSettingsHandler(&handler);
}

// ---- Calculations
// ------------------------------------------------------------

bool App::Busy() const {
  const Circuit& circuit = options_.circuit;
  Circuit map = map_circuit_;
  map.rx = circuit.rx;
  return engine_.path_task().running() || engine_.map_task().running() ||
         engine_.profile_task().running() || playing_ || !path_asked_ ||
         ProfileIsOld() || path_circuit_ != circuit ||
         path_bands_ != options_.bands ||
         (open_[kMap] &&
          (!map_ready_ || map != circuit || map_mhz_ != options_.mhz));
}

std::vector<double> App::ProfileBands() const {
  auto bands = options_.bands;
  if (!IsChosen(options_.mhz)) {
    bands.insert(std::upper_bound(bands.begin(), bands.end(), options_.mhz),
                 options_.mhz);
  }
  return bands;
}

bool App::IsChosen(double mhz) const {
  return std::find(options_.bands.begin(), options_.bands.end(), mhz) !=
         options_.bands.end();
}

void App::AddBand(double mhz) {
  auto& bands = options_.bands;
  if (!IsChosen(mhz)) {
    if (bands.size() >= 30) return;
    bands.insert(std::upper_bound(bands.begin(), bands.end(), mhz), mhz);
  }
  options_.mhz = mhz;
}

void App::RemoveBand(double mhz) {
  auto& bands = options_.bands;
  if (bands.size() < 2) return;  // One must stay.
  bands.erase(std::remove(bands.begin(), bands.end(), mhz), bands.end());
  if (options_.mhz == mhz) options_.mhz = bands.front();
}

void App::SetMinute(int minute) {
  options_.minute = (minute % kDayMinutes + kDayMinutes) % kDayMinutes;
}

Circuit App::SliceCircuit() const {
  Circuit circuit = options_.circuit;
  if (!options_.slice_to_receiver) circuit.rx = options_.slice;
  return circuit;
}

bool App::ProfileIsOld() const {
  if (!open_[kProfile] || !visible_[kProfile]) return false;
  return !profile_asked_ || profile_circuit_ != SliceCircuit() ||
         profile_mhz_ != options_.mhz || profile_minute_ != options_.minute ||
         profile_bands_ != ProfileBands();
}

void App::UpdateGround(const Place& place, GroundKind kind, bool tx,
                       AntennaChoice* antenna) {
  if (!NeedsGround(antenna->kind)) {
    antenna->ground = Ground();
    return;
  }
  antenna->ground = GetGround(kind);
  if (kind != GroundKind::kMap) return;
  const auto map = ground_maps_.map();
  if (map == nullptr) return;
  FoundGround& found = found_ground_[tx ? 0 : 1];
  if (found.map != map || !(found.place == place)) {
    found = {map, place, map->Find(place)};
  }
  antenna->ground = found.conductivity ? MakeGround(*found.conductivity)
                                       : GetGround(GroundKind::kSea);
}

void App::ImportGround(const std::string& path) {
  show_ground_map_ = true;
  ground_file_ = path;
  ground_maps_.Import(path);
}

void App::Calculate() {
  Animate();
  UpdateGround(options_.circuit.tx, options_.tx_ground, true,
               &options_.circuit.tx_antenna);
  UpdateGround(options_.circuit.rx, options_.rx_ground, false,
               &options_.circuit.rx_antenna);
  // While the user moves the time, let each calculation finish. The newest
  // values come next.
  const Circuit& circuit = options_.circuit;
  const bool other = !details_asked_ || details_circuit_ != circuit ||
                     details_mhz_ != options_.mhz;
  if (other || details_minute_ != options_.minute) {
    if (other) day_ = engine_.GetDay(circuit, options_.mhz);
    details_ = engine_.GetDetails(circuit, options_.mhz, NearestHour());
    details_.prediction = AtMinute(day_, options_.minute);
    details_asked_ = true;
    details_circuit_ = circuit;
    details_mhz_ = options_.mhz;
    details_minute_ = options_.minute;
  }
  if (!engine_.path_task().running() &&
      (!path_asked_ || path_circuit_ != circuit ||
       path_bands_ != options_.bands)) {
    path_asked_ = true;
    path_circuit_ = circuit;
    path_bands_ = options_.bands;
    engine_.StartPath(circuit, path_bands_);
  }
  if (!engine_.profile_task().running() && ProfileIsOld()) {
    profile_asked_ = true;
    profile_circuit_ = SliceCircuit();
    profile_mhz_ = options_.mhz;
    profile_minute_ = options_.minute;
    profile_bands_ = ProfileBands();
    engine_.StartProfile(profile_circuit_, profile_mhz_, profile_minute_ / 60.0,
                         profile_bands_);
  }
  if (open_[kMap]) UpdateMap();
}

void App::UpdateMap() {
  // The map doesn't depend on the place of the receiver, only on its antenna.
  Circuit circuit = options_.circuit;
  circuit.rx = Place();
  if (map_circuit_ != circuit || map_mhz_ != options_.mhz || !map_asked_) {
    map_asked_ = true;
    map_circuit_ = circuit;
    map_mhz_ = options_.mhz;
    hour_maps_.fill(nullptr);
    hour_tried_.fill(false);
    shown_minute_ = -1;
  }
  // Ask this first: a task can end between the two lines.
  const bool running = engine_.map_task().running();
  if (const auto result = engine_.map_result(); result != nullptr) {
    Circuit made_for = result->circuit;
    made_for.rx = Place();
    if (made_for == map_circuit_ && result->mhz == map_mhz_) {
      hour_maps_[std::lround(result->hour)] = result;
    }
  }

  const int before = options_.minute / 60;
  const int after = (before + (options_.minute % 60 > 0 ? 1 : 0)) % kHours;
  const auto missing = [&](int hour) {
    return hour_maps_[hour] == nullptr && !hour_tried_[hour];
  };
  if (!running) {
    const auto needed = NeededHours();
    for (int i = 0; i < kHours; ++i) {
      const int hour = (before + i) % kHours;
      if (!needed[hour] || !missing(hour)) continue;
      hour_tried_[hour] = true;
      hour_running_ = hour;
      engine_.StartMap(circuit, options_.mhz, hour);
      break;
    }
  }

  if (hour_maps_[before] != nullptr && hour_maps_[after] != nullptr) {
    if (shown_minute_ != options_.minute) {
      shown_map_ = before == after ? hour_maps_[before]
                                   : Blend(hour_maps_[before],
                                           hour_maps_[after], options_.minute);
      shown_minute_ = options_.minute;
    }
    map_ready_ = true;
  } else {  // Without a map after a try, there is an error to show.
    map_ready_ =
        !engine_.map_task().running() && !missing(before) && !missing(after);
  }
}

std::array<bool, kHours> App::NeededHours() const {
  std::array<bool, kHours> needed = {};
  const auto add = [&](int minute) {
    const int hour = minute / 60 % kHours;
    needed[hour] = true;
    if (minute % 60 > 0) needed[(hour + 1) % kHours] = true;
  };
  add(options_.minute);
  if (!playing_) return needed;
  // The first round goes on from the chosen time. The others start at `from`.
  const int length = options_.to > options_.from
                         ? options_.to - options_.from
                         : options_.to - options_.from + kDayMinutes;
  const int past =
      (options_.minute - options_.from + kDayMinutes) % kDayMinutes;
  for (const int start : {past, 0}) {
    for (int i = start; i <= length && i < kDayMinutes; i += options_.step) {
      add(options_.from + i);
    }
  }
  return needed;
}

bool App::HourIsDone(int hour) const {
  return hour_maps_[hour] != nullptr ||
         (hour_tried_[hour] &&
          !(hour == hour_running_ && engine_.map_task().running()));
}

bool App::WaitsForMaps() const {
  if (!playing_ && shown_map_ != nullptr) return false;
  const auto needed = NeededHours();
  for (int hour = 0; hour < kHours; ++hour) {
    if (needed[hour] && !HourIsDone(hour)) return true;
  }
  return false;
}

void App::DrawWaiting(ImVec2 origin, ImVec2 size) const {
  const auto needed = NeededHours();
  int total = 0;
  int done = 0;
  for (int hour = 0; hour < kHours; ++hour) {
    if (!needed[hour]) continue;
    ++total;
    if (HourIsDone(hour)) ++done;
  }
  float share = static_cast<float>(done);
  if (hour_running_ >= 0 && needed[hour_running_] &&
      !HourIsDone(hour_running_)) {
    share += std::min(engine_.map_task().progress(), 1.0f);
  }
  share /= static_cast<float>(std::max(total, 1));

  const float font = ImGui::GetFontSize();
  const char* title = "Waiting for the calculations";
  char count[48];
  std::snprintf(count, sizeof(count), "Map %d of %d", std::min(done + 1, total),
                total);
  char percent[8];
  std::snprintf(percent, sizeof(percent), "%d%%",
                static_cast<int>(share * 100.0f));
  const ImVec2 title_size = ImGui::CalcTextSize(title);
  const ImVec2 count_size = ImGui::CalcTextSize(count);
  const ImVec2 percent_size = ImGui::CalcTextSize(percent);

  const float radius = font * 2.2f;
  const float thick = font * .35f;
  const float bar = std::max(title_size.x, font * 14.0f);
  const float bar_height = font * .5f;
  const ImVec2 panel(bar + font * 3.0f, radius * 2.0f + font * 6.2f);
  const ImVec2 middle(origin.x + size.x * .5f, origin.y + size.y * .5f);
  const ImVec2 low(middle.x - panel.x * .5f, middle.y - panel.y * .5f);
  const ImVec2 high(low.x + panel.x, low.y + panel.y);
  const float rounding = ImGui::GetStyle().FrameRounding;
  const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
  const ImU32 track = ImGui::GetColorU32(ImGuiCol_Text, .18f);
  const ImU32 full = ImGui::GetColorU32(ImGuiCol_CheckMark);

  ImDrawList* list = ImGui::GetWindowDrawList();
  list->PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y),
                     true);
  list->AddRectFilled(low, high, ImGui::GetColorU32(ImGuiCol_PopupBg),
                      rounding);
  list->AddRect(low, high, ImGui::GetColorU32(ImGuiCol_Border), rounding);

  // A circle with a turning arc
  ImVec2 at(middle.x, low.y + font * 1.2f + radius);
  list->AddCircle(at, radius, track, 0, thick);
  const float turn =
      static_cast<float>(std::fmod(ImGui::GetTime() * 3.5, 2.0 * IM_PI));
  list->PathArcTo(at, radius, turn, turn + IM_PI * .6f);
  list->PathStroke(full, 0, thick);
  list->AddText(
      ImVec2(at.x - percent_size.x * .5f, at.y - percent_size.y * .5f), text,
      percent);

  float y = at.y + radius + font * .9f;
  list->AddText(ImVec2(middle.x - title_size.x * .5f, y), text, title);
  y += font * 1.6f;
  const ImVec2 bar_low(middle.x - bar * .5f, y);
  const ImVec2 bar_high(middle.x + bar * .5f, y + bar_height);
  list->AddRectFilled(bar_low, bar_high, track, bar_height * .5f);
  if (share > 0.0f) {
    const float width = std::max(bar * share, bar_height);
    list->AddRectFilled(bar_low, ImVec2(bar_low.x + width, bar_high.y), full,
                        bar_height * .5f);
  }
  y += bar_height + font * .5f;
  list->AddText(ImVec2(middle.x - count_size.x * .5f, y), text, count);
  list->PopClipRect();
}

void App::Animate() {
  if (!playing_ || ImGui::GetTime() < next_picture_) return;
  // All maps come first, so that the animation doesn't stop on its way.
  if (open_[kMap] && WaitsForMaps()) return;
  // Let the windows show this picture first.
  if (open_[kMap] && !map_ready_) return;
  if (ProfileIsOld() || engine_.profile_task().running()) return;
  const int length = options_.to > options_.from
                         ? options_.to - options_.from
                         : options_.to - options_.from + kDayMinutes;
  const int past =
      (options_.minute - options_.from + kDayMinutes) % kDayMinutes;
  const int next = past + options_.step;
  const bool again = next > length || next >= kDayMinutes;
  SetMinute(options_.from + (again ? 0 : next));
  next_picture_ = ImGui::GetTime() + kPause[options_.speed];
}

// ---- Windows
// -----------------------------------------------------------------

void App::DrawMenu() {
  if (!ImGui::BeginMainMenuBar()) return;
  if (ImGui::BeginMenu("View")) {
    ImGui::SeparatorText("Windows");
    for (int i = 0; i < kWindows; ++i) {
      ImGui::MenuItem(WindowName(i), nullptr, &open_[i]);
    }
    if (ImGui::MenuItem("Put all windows back")) reset_layout_ = true;
    ImGui::SeparatorText("Colours");
    if (ImGui::BeginMenu("Style")) {
      for (int i = 0; i < kThemes; ++i) {
        if (ImGui::MenuItem(GetTheme(i).name, nullptr, options_.theme == i)) {
          options_.theme = i;
          style_changed_ = true;
        }
      }
      if (theme().scan_lines) {
        ImGui::Separator();
        ImGui::MenuItem("Lines of an old screen", nullptr, &options_.effects);
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Colour scale")) {
      if (ImGui::MenuItem("From the style", nullptr, options_.palette < 0)) {
        options_.palette = -1;
      }
      ImGui::Separator();
      for (int i = 0; i < kPalettes; ++i) {
        if (ImGui::MenuItem(PaletteName(i), nullptr, options_.palette == i)) {
          options_.palette = i;
        }
      }
      ImGui::EndMenu();
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Tools")) {
    if (ImGui::MenuItem("Copy the results for a spreadsheet", nullptr, false,
                        engine_.path_result() != nullptr)) {
      CopyBands();
    }
    if (ImGui::MenuItem("Map of the ground from ITU...")) {
      show_ground_map_ = true;
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Help")) {
    ImGui::SeparatorText("How to use it");
    ImGui::TextUnformatted(
        "1. Click the bands you want in the settings on the left.\n"
        "2. Enter the two locations, or click the map for the receiver.\n"
        "3. Move the time at the bottom, or press Play.");
    ImGui::SeparatorText("About");
    ImGui::Text("HelioHop %s", P533Version());
    ImGui::TextUnformatted(
        "HF predictions by ITU-R P.533, with noise by P.372.\n"
        "Coastlines and borders: Natural Earth.\n"
        "Interface: Dear ImGui and GLFW.");
    ImGui::EndMenu();
  }
  const bool map = engine_.map_task().running();
  if (map || engine_.path_task().running()) {
    const float progress =
        (map ? engine_.map_task() : engine_.path_task()).progress();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::GetFontSize() * 11);
    ImGui::ProgressBar(progress, ImVec2(ImGui::GetFontSize() * 10, 0),
                       "Calculating");
  }
  ImGui::EndMainMenuBar();
}

void App::BuildLayout(ImGuiID dockspace) {
  ImGui::DockBuilderRemoveNode(dockspace);
  ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(dockspace, ImGui::GetMainViewport()->WorkSize);
  ImGuiID main = dockspace;
  const ImGuiID left =
      ImGui::DockBuilderSplitNode(main, ImGuiDir_Left, .24f, nullptr, &main);
  ImGuiID top = 0;
  ImGuiID bottom = 0;
  ImGui::DockBuilderSplitNode(main, ImGuiDir_Down, .42f, &bottom, &top);
  ImGuiID right = 0;
  ImGuiID details = 0;
  ImGui::DockBuilderSplitNode(top, ImGuiDir_Right, .28f, &details, &top);
  ImGui::DockBuilderSplitNode(bottom, ImGuiDir_Right, .52f, &right, &bottom);
  ImGui::DockBuilderDockWindow(WindowName(kSettings), left);
  ImGui::DockBuilderDockWindow(WindowName(kMap), top);
  ImGui::DockBuilderDockWindow(WindowName(kDetails), details);
  ImGui::DockBuilderDockWindow(WindowName(kChart), bottom);
  ImGui::DockBuilderDockWindow(WindowName(kProfile), right);
  ImGui::DockBuilderDockWindow(WindowName(kBands), right);
  ImGui::DockBuilderDockWindow(WindowName(kDay), right);
  ImGui::DockBuilderFinish(dockspace);
  std::fill(std::begin(open_), std::end(open_), true);
}

void App::ScaleLayout(ImGuiID dockspace) {
  const ImVec2 size = ImGui::GetMainViewport()->Size;
  if (size.x < 1.0f || size.y < 1.0f) return;  // Minimised
  const ImVec2 old = layout_size_;
  layout_size_ = size;
  if (old.x < 1.0f || (old.x == size.x && old.y == size.y)) return;
  const ImVec2 ratio(size.x / old.x, size.y / old.y);
  const auto scale = [ratio](const auto& self, ImGuiDockNode* node) -> void {
    if (node == nullptr) return;
    node->SizeRef.x *= ratio.x;
    node->SizeRef.y *= ratio.y;
    self(self, node->ChildNodes[0]);
    self(self, node->ChildNodes[1]);
  };
  scale(scale, ImGui::DockBuilderGetNode(dockspace));
}

void App::set_window_size(const WindowSize& size) {
  if (size.width == window_size_.width && size.height == window_size_.height &&
      size.maximized == window_size_.maximized) {
    return;
  }
  window_size_ = size;
  ImGui::MarkIniSettingsDirty();
}

void App::DrawFrame() {
  if (style_changed_) {
    ApplyStyle(scale_);
    ImGui::MarkIniSettingsDirty();
    style_changed_ = false;
  }
  if (theme().scan_lines && options_.effects) DrawScanLines(scale_);
  DrawMenu();
  const ImGuiID dockspace = ImHashStr("Main dockspace");
  if (reset_layout_ || ImGui::DockBuilderGetNode(dockspace) == nullptr) {
    BuildLayout(dockspace);
    reset_layout_ = false;
  }
  DrawTimeBar();
  ScaleLayout(dockspace);
  ImGui::DockSpaceOverViewport(dockspace, ImGui::GetMainViewport());

  using Draw = void (App::*)();
  constexpr Draw kDraw[kWindows] = {
      &App::DrawSettings, &App::DrawMap,     &App::DrawChart,  &App::DrawBands,
      &App::DrawDay,      &App::DrawDetails, &App::DrawProfile};
  Calculate();
  const Options before = options_;
  for (int i = 0; i < kWindows; ++i) {
    if (!open_[i]) continue;
    if (i == kProfile) {
      // Settings from before this window existed have no place for it.
      const ImGuiWindow* bands = ImGui::FindWindowByName(WindowName(kBands));
      if (bands != nullptr && bands->DockId != 0) {
        ImGui::SetNextWindowDockID(bands->DockId, ImGuiCond_FirstUseEver);
      }
      if (show_profile_) ImGui::SetNextWindowFocus();
      show_profile_ = false;
    }
    visible_[i] = ImGui::Begin(WindowName(i), &open_[i]);
    if (visible_[i]) (this->*kDraw[i])();
    ImGui::End();
  }
  if (show_ground_map_) DrawGroundMap();
  if (before.tx_ground != options_.tx_ground ||
      before.rx_ground != options_.rx_ground ||
      before.circuit != options_.circuit || before.mhz != options_.mhz ||
      before.minute != options_.minute || before.bands != options_.bands ||
      before.metric != options_.metric ||
      before.camera.kind != options_.camera.kind ||
      before.rays != options_.rays ||
      before.slice_to_receiver != options_.slice_to_receiver ||
      before.slice_text != options_.slice_text ||
      before.camera.lng != options_.camera.lng ||
      before.camera.zoom != options_.camera.zoom) {
    ImGui::MarkIniSettingsDirty();
  }
}

void App::DrawTimeBar() {
  const float font = ImGui::GetFontSize();
  const ImGuiStyle& style = ImGui::GetStyle();
  const float height = ImGui::GetFrameHeight() + style.WindowPadding.y * 2.0f;
  constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoScrollbar |
                                      ImGuiWindowFlags_NoScrollWithMouse |
                                      ImGuiWindowFlags_NoSavedSettings;
  if (ImGui::BeginViewportSideBar("##time", ImGui::GetMainViewport(),
                                  ImGuiDir_Down, height, kFlags)) {
    const Options before = options_;
    if (ImGui::Button(playing_ ? "Stop" : "Play", ImVec2(font * 4.0f, 0.0f))) {
      playing_ = !playing_;
      next_picture_ = 0.0;
    }
    ImGui::SetItemTooltip("Shows how the bands change through the day.");
    ImGui::SameLine();
    if (ImGui::ArrowButton("##earlier", ImGuiDir_Left)) {
      SetMinute(options_.minute - options_.step);
    }
    ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
    if (ImGui::ArrowButton("##later", ImGuiDir_Right)) {
      SetMinute(options_.minute + options_.step);
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::Text("%s UTC", FormatTime(options_.minute).c_str());
    ImGui::SameLine();
    const float step_width = font * 6.8f;
    const float time_width = font * 3.4f;
    const float speed_width = font * 5.2f;
    const float gap = style.ItemSpacing.x;
    const float text = ImGui::CalcTextSize("StepFromtoSpeed").x;
    const float rest = step_width + 2.0f * time_width + speed_width + text +
                       9.0f * gap + style.WindowPadding.x;
    int place = (options_.minute + options_.step / 2) / options_.step;
    const int last = kDayMinutes / options_.step - 1;
    place = std::min(place, last);
    ImGui::SetNextItemWidth(
        std::max(font * 8.0f, ImGui::GetContentRegionAvail().x - rest));
    if (ImGui::SliderInt("##minute", &place, 0, last, "",
                         ImGuiSliderFlags_NoInput)) {
      SetMinute(place * options_.step);
    }
    const auto label = [](const char* name) {
      ImGui::SameLine();
      ImGui::AlignTextToFramePadding();
      ImGui::TextUnformatted(name);
      ImGui::SameLine();
    };
    label("Step");
    int step = 0;
    for (int i = 0; i < static_cast<int>(std::size(kSteps)); ++i) {
      if (kSteps[i] == options_.step) step = i;
    }
    ImGui::SetNextItemWidth(step_width);
    if (ImGui::Combo("##step", &step, kStepNames,
                     static_cast<int>(std::size(kSteps)))) {
      options_.step = kSteps[step];
    }
    ImGui::SetItemTooltip(
        "The time between two pictures. P.533 calculates whole hours. The\n"
        "minutes between them are interpolated.");
    const auto time = [&](const char* id, std::string* written, int* minute,
                          int most) {
      if (written->empty()) *written = FormatTime(*minute);
      ImGui::SetNextItemWidth(time_width);
      ImGui::InputText(id, written);
      if (ImGui::IsItemDeactivatedAfterEdit()) {
        if (const auto value = ParseTime(*written)) {
          *minute = std::min(*value, most);
        }
        *written = FormatTime(*minute);
      }
      ImGui::SetItemTooltip(
          "The part of the day that Play shows, for example 18:30. It can go\n"
          "past midnight.");
    };
    label("From");
    time("##from", &from_text_, &options_.from, kDayMinutes - 1);
    label("to");
    time("##to", &to_text_, &options_.to, kDayMinutes);
    label("Speed");
    ImGui::SetNextItemWidth(speed_width);
    ImGui::Combo("##speed", &options_.speed, kSpeedNames,
                 static_cast<int>(std::size(kSpeedNames)));
    if (before.minute != options_.minute || before.step != options_.step ||
        before.from != options_.from || before.to != options_.to ||
        before.speed != options_.speed) {
      ImGui::MarkIniSettingsDirty();
    }
  }
  ImGui::End();
}

void App::DrawLocation(std::string* text, Place* place) {
  FormRow("Location");
  if (ImGui::InputText("##location", text)) {
    if (const auto parsed = ParsePlace(*text)) *place = *parsed;
  }
  ImGui::SetItemTooltip(
      "A locator like JN36bf, or latitude and longitude like 46.22, 6.13.");
  if (!ParsePlace(*text)) {
    ImGui::PushStyleColor(ImGuiCol_Text, ToColor32(theme().error));
    ImGui::TextWrapped("Not a locator or coordinates");
    ImGui::PopStyleColor();
  }
}

void App::DrawAntenna(AntennaChoice* antenna) {
  FormRow("Antenna");
  int kind = static_cast<int>(antenna->kind);
  if (ImGui::Combo("##antenna", &kind, kAntennaNames, kAntennaKinds)) {
    antenna->kind = static_cast<AntennaKind>(kind);
  }
  if (antenna->kind == AntennaKind::kDipole ||
      antenna->kind == AntennaKind::kYagi) {
    FormRow("Height");
    InputNumber("##height", &antenna->height, 1.0, 200.0, "%g m");
  } else if (antenna->kind == AntennaKind::kFile) {
    FormRow("File");
    ImGui::InputText("##file", &antenna->file,
                     ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SetItemTooltip(
        "The full path of a VOACAP type 13 file. Press Enter to load it.");
  }
}

void App::DrawGround(const AntennaChoice& antenna, GroundKind* ground) {
  if (!NeedsGround(antenna.kind)) return;
  FormRow("Ground");
  if (ImGui::BeginCombo("##ground", GroundName(*ground))) {
    for (int i = 0; i < kGroundKinds; ++i) {
      const GroundKind item = static_cast<GroundKind>(i);
      if (ImGui::Selectable(GroundName(item), item == *ground)) {
        *ground = item;
        if (item == GroundKind::kMap && ground_maps_.map() == nullptr) {
          show_ground_map_ = true;
        }
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SetItemTooltip(
      "The ground below the antenna. It matters most for a vertical.");
  if (*ground != GroundKind::kMap) return;
  if (ground_maps_.map() == nullptr) {
    ImGui::TextDisabled("No map yet: average");
    ImGui::SameLine();
    if (ImGui::SmallButton("Get it")) show_ground_map_ = true;
  } else if (antenna.ground == GetGround(GroundKind::kSea)) {
    ImGui::TextDisabled("Sea water here");
  } else {
    ImGui::TextDisabled("%g mS/m here", antenna.ground.conductivity);
  }
}

void App::DrawGroundMap() {
  const float font = ImGui::GetFontSize();
  ImGui::SetNextWindowSize(ImVec2(font * 34.0f, 0.0f), ImGuiCond_Always);
  const ImVec2 centre = ImGui::GetMainViewport()->GetCenter();
  ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(.5f, .5f));
  if (!ImGui::Begin("ITU map of the ground", &show_ground_map_,
                    ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoResize |
                        ImGuiWindowFlags_NoSavedSettings)) {
    ImGui::End();
    return;
  }
  const auto map = ground_maps_.map();
  if (map != nullptr) {
    ImGui::Text("Ready: %d areas.", map->areas());
  } else {
    ImGui::TextUnformatted("Not downloaded yet.");
  }
  ImGui::TextWrapped(
      "The World Atlas of Ground Conductivities (Rec. ITU-R P.832-4) shows how "
      "well the ground conducts at each place. To use it, choose \"ITU map\" "
      "as "
      "the ground of a station. It was made for medium waves, so on shortwave "
      "it is only a guide.");
  ImGui::SeparatorText("Licence");
  ImGui::TextWrapped(
      "The map belongs to ITU, so this program doesn't contain it. The licence "
      "is CC BY-NC-ND 3.0 IGO: name ITU as the source, don't use the map "
      "commercially, and don't share changed versions.");
  ImGui::TextLinkOpenURL("Read the licence",
                         "https://creativecommons.org/licenses/by-nc-nd/3.0/"
                         "igo/");
  ImGui::SameLine();
  ImGui::TextLinkOpenURL("ITU's page", GroundMapStore::Page());

  ImGui::SeparatorText("Get the map");
  const bool running = ground_maps_.running();
  ImGui::BeginDisabled(running);
  if (ImGui::Button("Accept the licence and download (8 MB)")) {
    ground_maps_.Download();
  }
  ImGui::EndDisabled();
  if (running) {
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) ground_maps_.Cancel();
    ImGui::SameLine();
    ImGui::Text("%.1f MB", ground_maps_.megabytes());
  }
  ImGui::TextWrapped(
      "Or choose \"Download GeoJSON\" on ITU's page, then drop the file on the "
      "main window or write its path here:");
  ImGui::SetNextItemWidth(-ImGui::CalcTextSize("Import").x -
                          ImGui::GetStyle().FramePadding.x * 2.0f -
                          ImGui::GetStyle().ItemSpacing.x);
  const bool entered = ImGui::InputTextWithHint(
      "##file", "File", &ground_file_, ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SameLine();
  ImGui::BeginDisabled(running || ground_file_.empty());
  if (ImGui::Button("Import") || (entered && !ground_file_.empty())) {
    std::string path = ground_file_;
    // Windows copies a path with quotation marks.
    if (path.size() > 2 && path.front() == '"' && path.back() == '"') {
      path = path.substr(1, path.size() - 2);
    }
    ground_maps_.Import(path);
  }
  ImGui::EndDisabled();

  bool failed = false;
  const std::string message = ground_maps_.message(&failed);
  if (!message.empty()) {
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        failed ? ToColor32(theme().error) : ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::TextWrapped("%s", message.c_str());
    ImGui::PopStyleColor();
  }
  if (map != nullptr) {
    ImGui::Separator();
    ImGui::BeginDisabled(running);
    if (ImGui::Button("Remove the map")) ground_maps_.Remove();
    ImGui::EndDisabled();
  }
  ImGui::End();
}

void App::DrawBandButtons(const char* id, const std::vector<double>& bands) {
  const float font = ImGui::GetFontSize();
  const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
  float needed = font * 3.4f;
  for (const double mhz : bands) {
    if (!HasOwnName(mhz)) needed = font * 5.6f;
  }
  const float room = ImGui::GetContentRegionAvail().x;
  const int columns =
      std::max(1, static_cast<int>((room + gap) / (needed + gap)));
  const float width = (room - gap * (columns - 1)) / columns;
  ImGui::PushID(id);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
  for (size_t i = 0; i < bands.size(); ++i) {
    const double mhz = bands[i];
    const bool chosen = IsChosen(mhz);
    if (i % columns != 0) ImGui::SameLine();
    std::string name = BandName(mhz);
    if (name.compare(0, 3, "BC ") == 0) name = name.substr(3);
    if (chosen) {
      const ImU32 color = ToColor32(theme().accent);
      ImGui::PushStyleColor(ImGuiCol_Button, color);
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
      ImGui::PushStyleColor(ImGuiCol_Text, TextOn(color));
    } else {
      ImGui::PushStyleColor(ImGuiCol_Button,
                            ImGui::GetColorU32(ImGuiCol_FrameBg));
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                            ImGui::GetColorU32(ImGuiCol_FrameBgHovered));
      ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetColorU32(ImGuiCol_Text));
    }
    ImGui::PushID(static_cast<int>(i));
    if (ImGui::Button(name.c_str(), ImVec2(width, 0.0f))) {
      if (chosen) {
        RemoveBand(mhz);
      } else {
        AddBand(mhz);
      }
    }
    ImGui::PopID();
    ImGui::PopStyleColor(3);
    if (chosen && mhz == options_.mhz) {  // The one on the map
      ImGui::GetWindowDrawList()->AddRect(
          ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
          ImGui::GetColorU32(ImGuiCol_Text), ImGui::GetStyle().FrameRounding, 0,
          2.0f * scale_);
    }
    ImGui::SetItemTooltip("%g MHz. Click to %s it.", mhz,
                          chosen ? "remove" : "add");
  }
  ImGui::PopStyleVar();
  ImGui::PopID();
}

void App::DrawBandChoice() {
  auto& bands = options_.bands;
  std::vector<double> amateur;
  std::vector<double> broadcast;
  std::vector<double> own;
  for (const Band& band : kAmateur) amateur.push_back(band.mhz);
  for (const Band& band : kBroadcast) broadcast.push_back(band.mhz);
  for (const double mhz : bands) {
    if (!HasOwnName(mhz)) own.push_back(mhz);
  }
  const auto buttons = [&](const char* title, const std::vector<double>& all) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float right = ImGui::CalcTextSize("AllNone").x +
                        4.0f * style.FramePadding.x + style.ItemSpacing.x;
    ImGui::PushID(title);
    ImGui::TextDisabled("%s", title);
    ImGui::SameLine(ImGui::GetContentRegionMax().x - right);
    if (ImGui::SmallButton("All")) {
      const double mhz = options_.mhz;
      for (const double band : all) AddBand(band);
      options_.mhz = mhz;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("None")) {
      for (const double band : all) RemoveBand(band);
    }
    ImGui::PopID();
    DrawBandButtons(title, all);
  };
  buttons("Amateur", amateur);
  buttons("Broadcast", broadcast);

  ImGui::TextDisabled("Other frequencies");
  if (!own.empty()) DrawBandButtons("own", own);
  const float button =
      ImGui::CalcTextSize("Add").x + ImGui::GetStyle().FramePadding.x * 2.0f;
  ImGui::SetNextItemWidth(-button - ImGui::GetStyle().ItemSpacing.x);
  const bool entered =
      ImGui::InputTextWithHint("##new", "MHz, such as 5.0, 27.205", &new_bands_,
                               ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SetItemTooltip("One or more frequencies from 1.6 to 30 MHz.");
  ImGui::SameLine();
  if (ImGui::Button("Add") || entered) {
    const auto written = ParseFrequencies(new_bands_);
    for (const double mhz : written) AddBand(mhz);
    if (!written.empty()) new_bands_.clear();
  }

  if (!BeginForm("shown")) return;
  FormRow("On the map");
  if (ImGui::BeginCombo("##shown", BandName(options_.mhz).c_str())) {
    for (const double mhz : bands) {
      if (ImGui::Selectable(BandName(mhz).c_str(), mhz == options_.mhz)) {
        options_.mhz = mhz;
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SetItemTooltip(
      "The map, Hours and Details show one frequency at a time.");
  ImGui::EndTable();
}

void App::DrawSettings() {
  Circuit& c = options_.circuit;
  if (const std::string error = engine_.error(); !error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, ToColor32(theme().error));
    ImGui::TextWrapped("%s", error.c_str());
    ImGui::PopStyleColor();
  }
  const auto section = [](const char* title) {
    return ImGui::CollapsingHeader(title, ImGuiTreeNodeFlags_DefaultOpen);
  };

  if (section("Bands")) DrawBandChoice();

  if (section("Transmitter") && BeginForm("transmitter")) {
    ImGui::PushID("tx");
    DrawLocation(&options_.tx_text, &c.tx);
    FormRow("Power");
    InputNumber("##power", &c.watts, 1.0, 1e6, "%g W");
    DrawAntenna(&c.tx_antenna);
    if (IsDirectional(c.tx_antenna.kind)) {
      FormRow("Points to");
      int fixed = c.tx_turns ? 0 : 1;
      ImGui::Combo("##turns", &fixed, "The receiver\0A fixed direction\0");
      c.tx_turns = fixed == 0;
      if (!c.tx_turns) {
        FormRow("Direction");
        InputNumber("##heading", &c.tx_heading, 0.0, 360.0, "%g°");
      }
    }
    DrawGround(c.tx_antenna, &options_.tx_ground);
    ImGui::PopID();
    ImGui::EndTable();
  }

  if (section("Receiver") && BeginForm("receiver")) {
    ImGui::PushID("rx");
    DrawLocation(&options_.rx_text, &c.rx);
    DrawAntenna(&c.rx_antenna);
    DrawGround(c.rx_antenna, &options_.rx_ground);
    FormRow("Local noise");
    const char* noise = kNoises[0].name;
    for (const Noise& item : kNoises) {
      if (item.value == c.noise) noise = item.name;
    }
    if (ImGui::BeginCombo("##noise", noise)) {
      for (const Noise& item : kNoises) {
        if (ImGui::Selectable(item.name, item.value == c.noise)) {
          c.noise = item.value;
        }
      }
      ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("The electrical noise around the receiver.");

    FormRow("Listens to");
    const SignalMode* signal = nullptr;
    for (const SignalMode& mode : kSignalModes) {
      if (mode.bandwidth == c.bandwidth && mode.snr == c.snr_needed) {
        signal = &mode;
      }
    }
    if (signal == nullptr) own_signal_ = true;
    if (ImGui::BeginCombo("##mode",
                          own_signal_ ? "Own values" : signal->name)) {
      for (const SignalMode& mode : kSignalModes) {
        if (ImGui::Selectable(mode.name, !own_signal_ && signal == &mode)) {
          own_signal_ = false;
          c.bandwidth = mode.bandwidth;
          c.snr_needed = mode.snr;
        }
      }
      if (ImGui::Selectable("Own values", own_signal_)) own_signal_ = true;
      ImGui::EndCombo();
    }
    if (own_signal_) {
      FormRow("Bandwidth");
      InputNumber("##bandwidth", &c.bandwidth, 1.0, 1e5, "%g Hz");
      FormRow("SNR needed");
      InputNumber("##snr", &c.snr_needed, -30.0, 100.0, "%g dB");
    } else {
      ImGui::TextDisabled("Needs %g dB in %g Hz", c.snr_needed, c.bandwidth);
    }
    FormRow("Path");
    int way = c.long_path ? 1 : 0;
    ImGui::Combo("##path", &way, "Short\0Long, around the Earth\0");
    c.long_path = way == 1;
    ImGui::PopID();
    ImGui::EndTable();
  }

  if (section("Date and Sun") && BeginForm("date")) {
    FormRow("Month");
    ImGui::Combo("##month", &c.month, kMonths, 12);
    FormRow("Year");
    int year = c.year;
    if (ImGui::InputInt("##year", &year)) {
      c.year = std::clamp(year, 1900, 2100);
    }
    FormRow("Sunspots");
    ImGui::InputInt("##ssn", &c.ssn);
    c.ssn = std::clamp(c.ssn, 1, 311);
    ImGui::SetItemTooltip(
        "The smoothed number (R12) on the old scale that P.533 uses.\n"
        "Multiply numbers published since 2015 by 0.6.");
    ImGui::EndTable();
  }
}

void App::DrawMap() {
  ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12.0f);
  int metric = static_cast<int>(options_.metric);
  if (ImGui::BeginCombo("##metric", MetricName(options_.metric))) {
    for (int i = 0; i < kMetrics; ++i) {
      if (ImGui::Selectable(MetricName(static_cast<Metric>(i)), i == metric)) {
        options_.metric = static_cast<Metric>(i);
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SetItemTooltip("What the colours show, here and in the other windows");
  ImGui::SameLine();
  constexpr const char* kKinds[kMapKinds] = {
      "Flat", "Globe", "Azimuthal, equal distance", "Azimuthal, equal area"};
  MapCamera& camera = options_.camera;
  const auto to_transmitter = [&] {
    camera.lat = options_.circuit.tx.lat;
    camera.lng = options_.circuit.tx.lng;
  };
  ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
  int kind = static_cast<int>(camera.kind);
  if (ImGui::Combo("##projection", &kind, kKinds, kMapKinds)) {
    camera.kind = static_cast<MapKind>(kind);
    camera.zoom = 1.0;
    if (camera.kind != MapKind::kFlat) to_transmitter();
  }
  ImGui::SetItemTooltip(
      "The azimuthal maps show the direction and the distance from the "
      "middle,\n"
      "which is the transmitter until you drag the map.");

  if (!(centred_tx_ == options_.circuit.tx)) {
    if (centred_tx_.lat == camera.lat && centred_tx_.lng == camera.lng &&
        camera.kind != MapKind::kFlat) {
      to_transmitter();
    }
    centred_tx_ = options_.circuit.tx;
  }

  const bool waits = WaitsForMaps();
  const auto result = waits ? nullptr : shown_map_;
  const double hour = options_.minute / 60.0;
  if (result != nullptr) {
    ImGui::SameLine();
    ImGui::Text(
        "%s, %s, %s UTC", BandName(result->mhz).c_str(),
        kMonths[result->circuit.month],
        FormatTime(static_cast<int>(std::lround(result->hour * 60.0))).c_str());
  }
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.y -= LegendHeight() + ImGui::GetStyle().ItemSpacing.y;
  Circuit shown = options_.circuit;
  if (result != nullptr) shown.month = result->circuit.month;
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const MapView::Clicks clicks =
      map_view_.Draw(size, result, shown,
                     open_[kProfile] && !options_.slice_to_receiver
                         ? std::optional<Place>(options_.slice)
                         : std::nullopt,
                     hour, options_.metric, Colors(), theme(), &camera);
  if (waits) DrawWaiting(origin, size);
  if (clicks.tx) {
    options_.circuit.tx = *clicks.tx;
    options_.tx_text = ToLocator(*clicks.tx);
    options_.circuit.tx = *ParsePlace(options_.tx_text);
  }
  if (clicks.slice) {
    options_.slice_text = ToLocator(*clicks.slice);
    options_.slice = *ParsePlace(options_.slice_text);
    options_.slice_to_receiver = false;
    open_[kProfile] = true;
    show_profile_ = true;
  }
  if (clicks.rx) {
    options_.rx_text = ToLocator(*clicks.rx);
    options_.circuit.rx = *ParsePlace(options_.rx_text);
  }
  DrawLegend(options_.metric, Colors());
}

void App::DrawChart() {
  const auto result = engine_.path_result();
  ImVec2 size = ImGui::GetContentRegionAvail();
  const float font = ImGui::GetFontSize();
  size.y = std::max(size.y - LegendHeight() - font * 1.4f, font * 6.0f);
  ImGui::Text("%s. Lines: MUF on 10%%, 50%% and 90%% of days.",
              MetricName(options_.metric));
  size.y = std::max(ImGui::GetContentRegionAvail().y - LegendHeight() -
                        ImGui::GetStyle().ItemSpacing.y,
                    font * 6.0f);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("chart", size);
  const bool hovered = ImGui::IsItemHovered();
  const bool active = ImGui::IsItemActive();
  if (result == nullptr) return;

  ImDrawList* list = ImGui::GetWindowDrawList();
  const float left = origin.x + font * 2.6f;
  const float right = origin.x + size.x - 2.0f;
  const float top = origin.y + 2.0f;
  const float bottom = origin.y + size.y - font * 1.3f;
  constexpr double kLow = 1.5;
  constexpr double kHigh = 30.5;
  const float column = (right - left) / kHours;
  const auto to_y = [&](double mhz) {
    return bottom - static_cast<float>((std::clamp(mhz, kLow, kHigh) - kLow) /
                                       (kHigh - kLow)) *
                        (bottom - top);
  };
  for (size_t i = 0; i < result->chart.size(); ++i) {
    const float y1 = to_y(result->chart_mhz[i] + .5);
    const float y2 = to_y(result->chart_mhz[i] - .5);
    for (int hour = 0; hour < kHours; ++hour) {
      const Prediction& p = result->chart[i][hour];
      const int level =
          p.valid ? MetricLevel(options_.metric, MetricValue(options_.metric, p,
                                                             result->circuit))
                  : -1;
      if (level < 0) continue;
      list->AddRectFilled(ImVec2(left + hour * column, y1),
                          ImVec2(left + (hour + 1) * column, y2),
                          LevelColor(options_.metric, Colors(), level));
    }
  }
  for (int mhz = 5; mhz <= 30; mhz += 5) {
    const float y = to_y(mhz);
    list->AddLine(ImVec2(left, y), ImVec2(right, y), Muted(.18f));
    const std::string text = std::to_string(mhz);
    list->AddText(ImVec2(left - ImGui::CalcTextSize(text.c_str()).x - 6.0f,
                         y - font / 2.0f),
                  Muted(1.0f), text.c_str());
  }
  for (int hour = 0; hour < kHours; hour += 3) {
    char text[16];
    std::snprintf(text, sizeof(text), "%02d", hour);
    list->AddText(ImVec2(left + (hour + .5f) * column -
                             ImGui::CalcTextSize(text).x / 2.0f,
                         bottom + 2.0f),
                  Muted(1.0f), text);
  }
  list->AddRect(ImVec2(left, top), ImVec2(right, bottom), Muted(.5f));

  // The MUF doesn't depend on the frequency of the prediction.
  const auto muf = [&](float Prediction::* member, float width) {
    ImVec2 points[kHours];
    int count = 0;
    for (int hour = 0; hour < kHours; ++hour) {
      const Prediction& p = result->chart[0][hour];
      if (!p.valid || p.*member <= 0.0f) continue;
      points[count++] = ImVec2(left + (hour + .5f) * column, to_y(p.*member));
    }
    list->AddPolyline(points, count, ToColor32(theme().halo, 200),
                      (width + 2.0f) * scale_);
    list->AddPolyline(points, count, ToColor32(theme().line), width * scale_);
  };
  muf(&Prediction::muf_high, 1.0f);
  muf(&Prediction::muf_low, 1.0f);
  muf(&Prediction::muf, 2.4f);

  // The chosen hour and frequency
  const float x = left + options_.minute / 60.0f * column;
  list->AddRect(ImVec2(x, top), ImVec2(std::min(x + column, right), bottom),
                ToColor32(theme().cursor), 0.0f, 0, 1.6f * scale_);
  const float y = to_y(options_.mhz);
  list->AddLine(ImVec2(left, y), ImVec2(right, y), ToColor32(theme().cursor),
                1.6f * scale_);
  char chosen[32];
  std::snprintf(chosen, sizeof(chosen), "%g MHz", options_.mhz);
  const ImVec2 area = ImGui::CalcTextSize(chosen);
  const float gap = 3.0f * scale_;
  // On the left, or on the right when the chosen hour is there. Above the line,
  // or below it at the top of the chart.
  const float label_x = x < left + area.x + 4.0f * gap
                            ? right - area.x - 2.0f * gap
                            : left + 2.0f * gap;
  const float label_y =
      y - area.y - 2.0f * gap < top ? y + gap : y - area.y - gap;
  list->AddRectFilled(ImVec2(label_x - gap, label_y),
                      ImVec2(label_x + area.x + gap, label_y + area.y),
                      ToColor32(theme().window, 215), gap);
  list->AddText(ImVec2(label_x, label_y), ToColor32(theme().text), chosen);

  const ImVec2 mouse = ImGui::GetIO().MousePos;
  if ((hovered || active) && mouse.x >= left && mouse.x < right &&
      mouse.y >= top && mouse.y <= bottom) {
    const int hour =
        std::clamp(static_cast<int>((mouse.x - left) / column), 0, 23);
    const double mhz = std::clamp(
        kLow + (bottom - mouse.y) / (bottom - top) * (kHigh - kLow), 1.6, 30.0);
    if (active) {
      SetMinute(hour * 60);
      options_.mhz = std::round(mhz * 10.0) / 10.0;
    }
    const int row = std::clamp(static_cast<int>(std::lround(mhz)) - 2, 0,
                               static_cast<int>(result->chart.size()) - 1);
    const Prediction& p = result->chart[row][hour];
    if (p.valid) {
      ImGui::SetTooltip(
          "%02d:00 UTC, %.0f MHz\nSNR %.0f dB, reliability %.0f%%\n%s, %s\n"
          "Open modes: %s\nMUF %.1f MHz",
          hour, result->chart_mhz[row], p.snr, p.reliability,
          FormatField(p.field).c_str(), FormatSUnits(p.power).c_str(),
          OpenModes(p, result->circuit), p.muf);
    }
  }
  DrawLegend(options_.metric, Colors());
}

void App::DrawBands() {
  const auto result = engine_.path_result();
  if (result == nullptr) return;
  const std::vector<double>& bands = result->band_mhz;
  ImGui::Text("%s by hour UTC. Click a cell to choose it.",
              MetricName(options_.metric));
  constexpr ImGuiTableFlags kFlags =
      ImGuiTableFlags_BordersInner | ImGuiTableFlags_SizingStretchSame |
      ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoPadInnerX |
      ImGuiTableFlags_NoPadOuterX;
  if (!ImGui::BeginTable("bands", kHours + 1, kFlags)) return;
  ImGui::TableSetupScrollFreeze(1, 1);
  ImGui::TableSetupColumn("Band", ImGuiTableColumnFlags_WidthFixed,
                          ImGui::GetFontSize() * 4.6f);
  for (int hour = 0; hour < kHours; ++hour) {
    ImGui::TableSetupColumn(std::to_string(hour).c_str());
  }
  ImGui::TableHeadersRow();
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * .82f);
  for (size_t i = 0; i < bands.size(); ++i) {
    ImGui::TableNextRow(0, ImGui::GetFontSize() * 1.7f);
    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    const std::string name = BandName(bands[i]);
    ImGui::TextUnformatted(name.c_str());
    ImGui::PushID(static_cast<int>(i));
    for (int hour = 0; hour < kHours; ++hour) {
      ImGui::TableNextColumn();
      const Prediction& p = result->bands[i][hour];
      const ImVec2 cell = ImGui::GetCursorScreenPos();
      const float width = ImGui::GetContentRegionAvail().x;
      const float height = ImGui::GetFontSize() * 1.7f;
      ImGui::PushID(hour);
      if (ImGui::InvisibleButton("cell",
                                 ImVec2(std::max(width, 1.0f), height))) {
        SetMinute(hour * 60);
        options_.mhz = bands[i];
      }
      ImGui::PopID();
      if (!p.valid) continue;
      ImDrawList* list = ImGui::GetWindowDrawList();
      const int level = MetricLevel(
          options_.metric, MetricValue(options_.metric, p, result->circuit));
      if (level >= 0) {
        const ImU32 color = LevelColor(options_.metric, Colors(), level);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color);
        const std::string text =
            ShortValue(options_.metric, p, result->circuit);
        const ImVec2 area = ImGui::CalcTextSize(text.c_str());
        if (area.x <= width) {
          list->AddText(ImVec2(cell.x + (width - area.x) / 2.0f,
                               cell.y + (height - area.y) / 2.0f),
                        TextOn(color), text.c_str());
        }
      }
      if (hour == NearestHour() && bands[i] == options_.mhz) {
        list->AddRect(cell, ImVec2(cell.x + width, cell.y + height),
                      ImGui::GetColorU32(ImGuiCol_Text), 0.0f, 0,
                      2.0f * scale_);
      }
      if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "%s (%g MHz), %02d:00 UTC\nSNR %.0f dB, reliability %.0f%%\n%s, "
            "%s\nOpen modes: %s",
            name.c_str(), bands[i], hour, p.snr, p.reliability,
            FormatField(p.field).c_str(), FormatSUnits(p.power).c_str(),
            OpenModes(p, result->circuit));
      }
    }
    ImGui::PopID();
  }
  ImGui::PopFont();
  ImGui::EndTable();
}

void App::DrawDay() {
  const float font = ImGui::GetFontSize();
  ImGui::Text("SNR at %.3f MHz (dB). Shade: 80%% of days. Dashes: needed.",
              options_.mhz);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.x = std::max(size.x, font * 10.0f);
  size.y = std::max(size.y, font * 6.0f);
  ImGui::InvisibleButton("day", size);
  float low = static_cast<float>(options_.circuit.snr_needed);
  float high = low;
  for (const Prediction& p : day_) {
    if (!p.valid) return;
    low = std::min(low, p.snr);
    high = std::max(high, p.snr_high);
  }
  // Very weak signals would hide the rest.
  low = std::max(std::floor(low / 10.0f) * 10.0f, -60.0f);
  high = std::ceil(high / 10.0f) * 10.0f + 10.0f;

  ImDrawList* list = ImGui::GetWindowDrawList();
  const float left = origin.x + font * 2.6f;
  const float right = origin.x + size.x - font;
  const float top = origin.y + font * .5f;
  const float bottom = origin.y + size.y - font * 1.4f;
  const auto at = [&](double hour, float value) {
    return ImVec2(
        left + (right - left) * static_cast<float>(std::min(hour, 23.0) / 23.0),
        bottom - (std::clamp(value, low, high) - low) / (high - low) *
                     (bottom - top));
  };
  const int step = high - low > 100.0f ? 20 : 10;
  for (int value = static_cast<int>(low); value <= high; value += step) {
    const ImVec2 start = at(0, static_cast<float>(value));
    list->AddLine(start, ImVec2(right, start.y), Muted(.15f));
    const std::string text = std::to_string(value);
    list->AddText(ImVec2(left - ImGui::CalcTextSize(text.c_str()).x - 6.0f,
                         start.y - font / 2.0f),
                  Muted(1.0f), text.c_str());
  }
  for (int hour = 0; hour < kHours; hour += 3) {
    char text[16];
    std::snprintf(text, sizeof(text), "%02d", hour);
    list->AddText(ImVec2(at(hour, low).x - ImGui::CalcTextSize(text).x / 2.0f,
                         bottom + 3.0f),
                  Muted(1.0f), text);
  }
  const ImU32 line = ToColor32(theme().series);
  ImVec2 points[kHours];
  for (int hour = 0; hour < kHours; ++hour) {
    points[hour] = at(hour, day_[hour].snr);
    if (hour == 0) continue;
    const Prediction& p = day_[hour - 1];
    const Prediction& q = day_[hour];
    list->AddQuadFilled(at(hour - 1, p.snr_high), at(hour, q.snr_high),
                        at(hour, q.snr_low), at(hour - 1, p.snr_low),
                        ToColor32(theme().series, 60));
  }
  list->AddPolyline(points, kHours, line, 2.4f * scale_);
  const float needed = at(0, static_cast<float>(options_.circuit.snr_needed)).y;
  for (float x = left; x < right; x += 12.0f * scale_) {
    list->AddLine(ImVec2(x, needed),
                  ImVec2(std::min(x + 7.0f * scale_, right), needed),
                  Muted(.9f), 1.4f * scale_);
  }
  const float now = at(options_.minute / 60.0, 0.0f).x;
  list->AddLine(ImVec2(now, top), ImVec2(now, bottom),
                ToColor32(theme().cursor), 1.6f * scale_);

  const float mouse = ImGui::GetIO().MousePos.x;
  const int hour = std::clamp(
      static_cast<int>(std::lround((mouse - left) / (right - left) * 23.0f)), 0,
      23);
  if (ImGui::IsItemActive()) SetMinute(hour * 60);
  if (ImGui::IsItemHovered()) {
    const Prediction& p = day_[hour];
    ImGui::SetTooltip(
        "%02d:00 UTC\nSNR %.0f dB (%.0f to %.0f dB on 80%% of days)\n"
        "Reliability %.0f%%",
        hour, p.snr, p.snr_low, p.snr_high, p.reliability);
  }
}

void App::DrawDetails() {
  const Prediction& p = details_.prediction;
  if (!p.valid) {
    ImGui::TextWrapped(
        engine_.error().empty()
            ? "There is no prediction. The stations must be at least 10 km "
              "apart."
            : "There is no prediction. The reason is at the top of Settings.");
    return;
  }
  ImGui::Text("%s at %s UTC", BandName(details_mhz_).c_str(),
              FormatTime(details_minute_).c_str());
  if (ImGui::BeginTable("values", 2, ImGuiTableFlags_SizingStretchProp)) {
    const auto row = [](const char* name, const std::string& value) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextDisabled("%s", name);
      ImGui::TableNextColumn();
      ImGui::TextWrapped("%s", value.c_str());
    };
    const auto format = [](const char* pattern, auto... values) {
      char text[128];
      std::snprintf(text, sizeof(text), pattern, values...);
      return std::string(text);
    };
    row("SNR", format("%.0f dB (%.0f to %.0f)", p.snr, p.snr_low, p.snr_high));
    row("Reliability", format("%.0f%% of days", p.reliability));
    row("Field strength", FormatField(p.field));
    row("Received power",
        format("%.0f dBm, %s", p.power, FormatSUnits(p.power).c_str()));
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextDisabled("Open modes");
    ImGui::TableNextColumn();
    DrawOpenModes(p, details_circuit_, Colors());
    row("MUF", format("%.1f MHz (%.1f to %.1f)", p.muf, p.muf_low, p.muf_high));
    row("Distance", format("%.0f km", details_.distance));
    row("Direction", format("%.0f° out, %.0f° back", details_.tx_bearing,
                            details_.rx_bearing));
    row("Elevation", format("%.0f°", details_.elevation));
    row("Noise", format("%.0f dB, mostly %s", details_.noise,
                        details_.noise_source.c_str()));
    ImGui::EndTable();
  }
  if (details_.modes.empty()) {
    if (details_.distance > 7000.0) {
      ImGui::TextWrapped(
          "P.533 doesn't use separate hops on paths over 7,000 km.");
    }
    return;
  }
  char title[32];
  std::snprintf(title, sizeof(title), "Hops at %02d:00",
                (details_minute_ + 30) / 60 % kHours);
  ImGui::SeparatorText(title);
  if (ImGui::BeginTable("modes", 5,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                            ImGuiTableFlags_SizingStretchProp)) {
    for (const char* name : {"Hops", "MUF", "Angle", "Height", "Field"}) {
      ImGui::TableSetupColumn(name);
    }
    ImGui::TableHeadersRow();
    for (const ModeResult& mode : details_.modes) {
      ImGui::TableNextRow();
      if (mode.dominant) {
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
                               ImGui::GetColorU32(ImGuiCol_Header));
      }
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(mode.name.c_str());
      ImGui::TableNextColumn();
      ImGui::Text("%.1f", mode.muf);
      ImGui::TableNextColumn();
      ImGui::Text("%.0f°", mode.elevation);
      ImGui::TableNextColumn();
      ImGui::Text("%.0f km", mode.height);
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(
          FormatField(static_cast<float>(mode.field)).c_str());
    }
    ImGui::EndTable();
  }
  ImGui::TextDisabled("The strongest one is highlighted.");
}

void App::DrawProfile() {
  int rays = static_cast<int>(options_.rays);
  ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
  if (ImGui::Combo("##rays", &rays,
                   "The chosen bands\0"
                   "One band at many angles\0")) {
    options_.rays = static_cast<ProfileRays>(rays);
  }
  ImGui::SetItemTooltip("Choose the bands in the settings.");
  ImGui::SameLine();
  if (ImGui::RadioButton("To the receiver", options_.slice_to_receiver)) {
    options_.slice_to_receiver = true;
  }
  ImGui::SameLine();
  if (ImGui::RadioButton("To", !options_.slice_to_receiver)) {
    options_.slice_to_receiver = false;
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
  if (ImGui::InputText("##slice", &options_.slice_text)) {
    if (const auto place = ParsePlace(options_.slice_text)) {
      options_.slice = *place;
      options_.slice_to_receiver = false;
    }
  }
  ImGui::SetItemTooltip(
      "A locator or coordinates. You can also right-click a place on the map.");
  if (!options_.slice_to_receiver && !ParsePlace(options_.slice_text)) {
    ImGui::SameLine();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ToColor32(theme().error)),
                       "Not a locator or coordinates");
  }

  const auto result = engine_.profile_result();
  if (result != nullptr) {
    ImGui::Text(
        "%.0f km at %.0f°, %s, %s UTC", result->km, result->bearing,
        kMonths[result->circuit.month],
        FormatTime(static_cast<int>(std::lround(result->hour * 60.0))).c_str());
    if (options_.rays == ProfileRays::kAngles) {
      ImGui::SameLine(0.0f, 0.0f);
      ImGui::Text(", %s", BandName(result->chosen.mhz).c_str());
    }
  }
  std::vector<std::string> names;
  if (result != nullptr) {
    for (const auto& band : result->bands) names.push_back(BandName(band.mhz));
  }
  const ProfileView::Look look = {
      options_.rays, options_.metric, Colors(), &theme(),
      result == nullptr || result->circuit.rx == options_.circuit.rx};
  if (const auto mhz = profile_view_.Draw(
          result, names, look,
          LegendHeight() + ImGui::GetStyle().ItemSpacing.y)) {
    options_.mhz = *mhz;
  }
  DrawLegend(options_.metric, Colors());
}

void App::CopyBands() const {
  const auto result = engine_.path_result();
  if (result == nullptr) return;
  std::string text =
      "MHz\tHour UTC\tSNR dB\tReliability %\tField dB(uV/m)\tPower dBm\t"
      "MUF MHz\n";
  for (size_t i = 0; i < result->bands.size(); ++i) {
    for (int hour = 0; hour < kHours; ++hour) {
      const Prediction& p = result->bands[i][hour];
      if (!p.valid) continue;
      char line[128];
      std::snprintf(line, sizeof(line),
                    "%g\t%d\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\n",
                    result->band_mhz[i], hour, p.snr, p.reliability, p.field,
                    p.power, p.muf);
      text += line;
    }
  }
  ImGui::SetClipboardText(text.c_str());
}

}  // namespace gui
