#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <utility>

#include "calendar.h"
#include "common.h"
#include "imgui_internal.h"
#include "imgui_stdlib.h"

namespace gui {
namespace {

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

constexpr int kSteps[] = {1440, 60, 30, 15, 10, 5, 1};  // Minutes
constexpr const char* kStepNames[] = {"1 day",      "1 hour",     "30 minutes",
                                      "15 minutes", "10 minutes", "5 minutes",
                                      "1 minute"};
constexpr const char* kSpeedNames[] = {"Slow", "Normal", "Fast"};
constexpr double kPause[] = {.8, .3, .07};   // Seconds between two pictures
constexpr int kLongest = 366 * kDayMinutes;  // Of the animation
constexpr int kDefaultStep = 60;
// From the scale of sunspot numbers since 2015 to the older one of P.533
// (ITU-R P.371-9)
constexpr double kOldScale = .6;

int MonthOf(int day) {
  const Date date = ToDate(day);
  return date.year * 12 + date.month;
}

// Keeps a day within the years of the calendar.
int LimitDay(int day) {
  return std::clamp(day, ToDays({kFirstYear, 0, 1}),
                    ToDays({kLastYear, 11, 31}));
}

// Reads a time of the settings file, like 2027-01-15 18:30.
std::optional<int> ParseDateTime(const std::string& text) {
  Date date = {};
  int hour = 0;
  int minute = 0;
  if (std::sscanf(text.c_str(), "%d-%d-%d %d:%d", &date.year, &date.month,
                  &date.day, &hour, &minute) < 3 ||
      date.year < kFirstYear || date.year > kLastYear || date.month < 1 ||
      date.month > 12 || date.day < 1 || date.day > 31 || hour < 0 ||
      hour > 23 || minute < 0 || minute > 59) {
    return {};
  }
  --date.month;
  return ToDays(date) * kDayMinutes + hour * 60 + minute;
}

std::string WriteDateTime(int time) {
  const Date date = ToDate(DayOf(time));
  char text[64];
  std::snprintf(text, sizeof(text), "%04d-%02d-%02d %s", date.year,
                date.month + 1, date.day, FormatMinute(MinuteOf(time)).c_str());
  return text;
}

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

App::App(std::string data_folder, std::string ground_path,
         std::string noaa_folder)
    : engine_(data_folder),
      ground_maps_(std::move(ground_path),
                   data_folder.empty()
                       ? ""
                       : data_folder + "GroundConductivity/gc_mf.json"),
      space_weather_(std::move(noaa_folder)) {
  options_.day = DayOf(CurrentTime());
  options_.start = options_.day * kDayMinutes;
  options_.stop = options_.start + kDayMinutes - 1;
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
  // Settings from before the calendar have a month and one day of animation.
  const auto whole_day = [&o](const Date& date) {
    o.day = ToDays(date);
    o.start = o.day * kDayMinutes;
    o.stop = o.start + kDayMinutes - 1;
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
    whole_day({static_cast<int>(within(kFirstYear, kLastYear)),
               ToDate(o.day).month, 15});
  } else if (key == "month") {
    whole_day({ToDate(o.day).year, whole(11), 15});
  } else if (key == "date") {
    if (const auto time = ParseDateTime(text)) o.day = DayOf(*time);
  } else if (key == "start") {
    if (const auto time = ParseDateTime(text)) o.start = *time;
  } else if (key == "stop") {
    if (const auto time = ParseDateTime(text)) {
      o.stop = std::clamp(*time, o.start, o.start + kLongest);
    }
  } else if (key == "local_time") {
    o.local_time = number != 0.0;
  } else if (key == "noaa") {
    o.noaa = number != 0.0;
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
    o.step = kDefaultStep;
    for (const int step : kSteps) {
      if (number == step) o.step = step;
    }
  } else if (key == "from") {  // Up to 14.3-yt1gs.4
    o.start = o.day * kDayMinutes + whole(kDayMinutes - 1);
  } else if (key == "to") {
    o.stop = o.day * kDayMinutes + std::min(whole(kDayMinutes), 1439);
    if (o.stop <= o.start) o.stop += kDayMinutes;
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
  out->appendf("date=%s\nstart=%s\nstop=%s\nlocal_time=%d\nnoaa=%d\n",
               WriteDateTime(o.day * kDayMinutes).c_str(),
               WriteDateTime(o.start).c_str(), WriteDateTime(o.stop).c_str(),
               o.local_time, o.noaa);
  out->appendf("step=%d\nspeed=%d\nprojection=%d\nbands=", o.step, o.speed,
               static_cast<int>(o.camera.kind));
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
  map.year = circuit.year;
  map.month = circuit.month;
  map.ssn = circuit.ssn;
  return engine_.path_task().running() || engine_.map_task().running() ||
         engine_.profile_task().running() || space_weather_.running() ||
         playing_ || !path_asked_ || ProfileIsOld() ||
         path_circuit_ != circuit || path_bands_ != options_.bands ||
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

void App::SetTime(int time) {
  options_.day = LimitDay(DayOf(time));
  options_.minute = MinuteOf(time);
}

void App::SetHour(int hour) {
  const int today = DayOf(ToShown(Now()));
  const int time = options_.day * kDayMinutes + hour * 60;
  for (const int other : {time, time - kDayMinutes, time + kDayMinutes}) {
    if (DayOf(ToShown(other)) == today) {
      SetTime(other);
      return;
    }
  }
  SetTime(time);
}

void App::SetDay(int time) {
  const int days = DayOf(ToShown(time)) - DayOf(ToShown(Now()));
  SetTime(time);
  const int day = DayOf(ToShown(Now()));
  if (day < DayOf(ToShown(options_.start)) ||
      day > DayOf(ToShown(options_.stop))) {
    // Without a change of the times of the day
    options_.start = FromShown(ToShown(options_.start) + days * kDayMinutes);
    options_.stop = FromShown(ToShown(options_.stop) + days * kDayMinutes);
    if (Now() < options_.start || Now() > options_.stop) {
      const int length = options_.stop - options_.start;
      options_.start =
          FromShown(day * kDayMinutes + MinuteOf(ToShown(options_.start)));
      options_.stop = options_.start + length;
    }
  }
}

int App::SpotsFor(int month) const {
  if (options_.noaa) {
    const auto data = space_weather_.data();
    const auto found = data->months.find(month);
    if (found != data->months.end()) {
      return std::clamp(
          static_cast<int>(std::lround(found->second.number * kOldScale)), 1,
          311);
    }
  }
  return options_.circuit.ssn;
}

void App::UpdateDate() {
  if (options_.noaa) space_weather_.DownloadIfOld();
  const Date date = ToDate(options_.day);
  options_.circuit.year = date.year;
  options_.circuit.month = date.month;
  options_.circuit.ssn = SpotsFor(MonthOf(options_.day));
}

int App::ColumnHour(int column) const {
  const int hours = DayOf(ZoneOffset(Now()) * kHours);
  return ((column - hours) % kHours + kHours) % kHours;
}

double App::ColumnOf(int minute) const {
  const int hours = DayOf(ZoneOffset(Now()) * kHours);
  return MinuteOf(minute + hours * 60) / 60.0;
}

std::string App::ShownMinute(int minute) const {
  return FormatMinute(MinuteOf(minute + ZoneOffset(Now())));
}

std::string App::ColumnLabel(int column) const {
  const std::string text = ShownMinute(ColumnHour(column) * 60);
  // Some time zones are not whole hours away from UTC.
  return text.substr(3) == "00" ? text.substr(0, 2) : text;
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
  UpdateDate();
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
  const auto common = [](Circuit circuit) {
    circuit.rx = Place();
    circuit.year = circuit.month = circuit.ssn = 0;
    return circuit;
  };
  const Circuit wanted = common(options_.circuit);
  if (map_circuit_ != wanted || map_mhz_ != options_.mhz || !map_asked_) {
    map_asked_ = true;
    map_circuit_ = wanted;
    map_mhz_ = options_.mhz;
    month_maps_.clear();
    shown_time_.reset();
  }
  const auto needed = NeededMaps();
  if (month_maps_.size() > 24) {  // Some megabytes each
    for (auto it = month_maps_.begin(); it != month_maps_.end();) {
      it = needed.count(it->first) == 0 ? month_maps_.erase(it) : ++it;
    }
  }
  for (const auto& [month, hours] : needed) {
    MonthMaps& maps = month_maps_[month];
    if (const int ssn = SpotsFor(month); maps.ssn != ssn) {
      maps = MonthMaps();
      maps.ssn = ssn;
      shown_time_.reset();
    }
  }
  // Ask this first: a task can end between the two lines.
  const bool running = engine_.map_task().running();
  if (const auto result = engine_.map_result();
      result != nullptr && common(result->circuit) == map_circuit_ &&
      result->mhz == map_mhz_) {
    const auto found =
        month_maps_.find(result->circuit.year * 12 + result->circuit.month);
    if (found != month_maps_.end() &&
        found->second.ssn == result->circuit.ssn) {
      found->second.maps[std::lround(result->hour)] = result;
    }
  }

  const int now = MonthOf(options_.day);
  const int before = options_.minute / 60;
  const int after = (before + (options_.minute % 60 > 0 ? 1 : 0)) % kHours;
  if (!running) {
    // The chosen time comes first, then the others in their order.
    const auto start = [&](int month, int hour) {
      MonthMaps& maps = month_maps_[month];
      if (maps.maps[hour] != nullptr || maps.tried[hour]) return false;
      maps.tried[hour] = true;
      running_month_ = month;
      running_hour_ = hour;
      Circuit circuit = options_.circuit;
      circuit.rx = Place();
      circuit.year = month / 12;
      circuit.month = month % 12;
      circuit.ssn = maps.ssn;
      engine_.StartMap(circuit, options_.mhz, hour);
      return true;
    };
    bool started = start(now, before) || start(now, after);
    for (const auto& [month, hours] : needed) {
      for (int hour = 0; hour < kHours && !started; ++hour) {
        started = hours[hour] && start(month, hour);
      }
    }
  }

  const MonthMaps& maps = month_maps_[now];
  if (maps.maps[before] != nullptr && maps.maps[after] != nullptr) {
    if (shown_time_ != Now()) {
      shown_map_ = before == after ? maps.maps[before]
                                   : Blend(maps.maps[before], maps.maps[after],
                                           options_.minute);
      shown_time_ = Now();
    }
    map_ready_ = true;
  } else {  // Without a map after a try, there is an error to show.
    map_ready_ = MapIsDone(now, before) && MapIsDone(now, after);
  }
}

std::map<int, App::Hours> App::NeededMaps() const {
  std::map<int, Hours> needed;
  const auto add = [](int time, Hours* hours) {
    const int minute = MinuteOf(time);
    (*hours)[minute / 60] = true;
    if (minute % 60 > 0) (*hours)[(minute / 60 + 1) % kHours] = true;
  };
  add(Now(), &needed[MonthOf(options_.day)]);
  if (!playing_) return needed;
  // The first round goes on from the chosen time. The others begin at the
  // start.
  for (int time : {Now(), options_.start}) {
    if (time < options_.start) continue;
    while (time <= options_.stop) {
      const int month = MonthOf(DayOf(time));
      Hours& hours = needed[month];
      add(time, &hours);
      int steps = 1;
      if (std::find(hours.begin(), hours.end(), false) == hours.end()) {
        // This month needs no more. Go on in the next one.
        const int next =
            ToDays({(month + 1) / 12, (month + 1) % 12, 1}) * kDayMinutes;
        steps = (next - time + options_.step - 1) / options_.step;
      }
      time += steps * options_.step;
    }
  }
  return needed;
}

bool App::MapIsDone(int month, int hour) const {
  const auto found = month_maps_.find(month);
  if (found == month_maps_.end()) return false;
  return found->second.maps[hour] != nullptr ||
         (found->second.tried[hour] &&
          !(month == running_month_ && hour == running_hour_ &&
            engine_.map_task().running()));
}

bool App::WaitsForMaps() const {
  if (!playing_ && shown_map_ != nullptr) return false;
  for (const auto& [month, hours] : NeededMaps()) {
    for (int hour = 0; hour < kHours; ++hour) {
      if (hours[hour] && !MapIsDone(month, hour)) return true;
    }
  }
  return false;
}

void App::DrawWaiting(ImVec2 origin, ImVec2 size) const {
  int total = 0;
  int done = 0;
  bool running = false;
  for (const auto& [month, hours] : NeededMaps()) {
    for (int hour = 0; hour < kHours; ++hour) {
      if (!hours[hour]) continue;
      ++total;
      if (MapIsDone(month, hour)) {
        ++done;
      } else if (month == running_month_ && hour == running_hour_) {
        running = true;
      }
    }
  }
  float share = static_cast<float>(done);
  if (running) share += std::min(engine_.map_task().progress(), 1.0f);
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
  // In a new month, the charts change too.
  if (path_circuit_ != options_.circuit || engine_.path_task().running()) {
    return;
  }
  const int next = Now() + options_.step;
  SetTime(next > options_.stop || next < options_.start ? options_.start
                                                        : next);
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
      before.day != options_.day || before.start != options_.start ||
      before.stop != options_.stop || before.speed != options_.speed ||
      before.local_time != options_.local_time ||
      before.noaa != options_.noaa || before.minute != options_.minute ||
      before.bands != options_.bands || before.metric != options_.metric ||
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
      if (playing_ && (Now() < options_.start || Now() > options_.stop)) {
        SetTime(options_.start);
      }
      next_picture_ = 0.0;
    }
    ImGui::SetItemTooltip(
        "Shows how the bands change from the start to the stop time.");
    ImGui::SameLine();
    if (ImGui::ArrowButton("##earlier", ImGuiDir_Left)) {
      SetTime(Now() - options_.step);
    }
    ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
    if (ImGui::ArrowButton("##later", ImGuiDir_Right)) {
      SetTime(Now() + options_.step);
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    const int shown = ToShown(Now());
    ImGui::Text("%s  %s %s", FormatDate(DayOf(shown)).c_str(),
                FormatMinute(MinuteOf(shown)).c_str(), ZoneName());
    ImGui::SameLine();
    const float step_width = font * 6.8f;
    const float rest = step_width + ImGui::CalcTextSize("Step").x +
                       3.0f * style.ItemSpacing.x + style.WindowPadding.x;
    // The slider covers the days of the animation from their first minute.
    const int first = DayOf(ToShown(options_.start)) * kDayMinutes;
    const int days =
        DayOf(ToShown(options_.stop)) - DayOf(ToShown(options_.start)) + 1;
    const int last = days * (kDayMinutes / options_.step) - 1;
    const bool by_day = options_.step == kDayMinutes;
    int place =
        (shown - first + (by_day ? 0 : options_.step / 2)) / options_.step;
    place = std::clamp(place, 0, last);
    ImGui::SetNextItemWidth(
        std::max(font * 8.0f, ImGui::GetContentRegionAvail().x - rest));
    ImGui::BeginDisabled(last == 0);
    if (ImGui::SliderInt("##minute", &place, 0, std::max(last, 1), "",
                         ImGuiSliderFlags_NoInput)) {
      SetTime(FromShown(first + place * options_.step +
                        (by_day ? MinuteOf(shown) : 0)));
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Step");
    ImGui::SameLine();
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
        "The time between two pictures. P.533 calculates whole hours of a\n"
        "month. The minutes between them are interpolated, and the days of a\n"
        "month have the same prediction.");
    if (before.minute != options_.minute || before.day != options_.day ||
        before.step != options_.step) {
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

  if (section("Date and Sun")) DrawDate();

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
}

bool App::InputTime(const char* id, std::string* written, int* time) {
  const int shown = ToShown(*time);
  // Follow the time, but not while the user writes.
  if (ImGui::GetActiveID() != ImGui::GetID(id)) {
    *written = FormatMinute(MinuteOf(shown));
  }
  ImGui::SetNextItemWidth(-1.0f);
  ImGui::InputText(id, written);
  const bool edited = ImGui::IsItemDeactivatedAfterEdit();
  ImGui::SetItemTooltip("For example 18:30, %s", ZoneName());
  if (!edited) return false;
  const auto minute = ParseTime(*written);
  if (!minute) return false;
  *time = FromShown(DayOf(shown) * kDayMinutes + *minute);
  return true;
}

void App::DrawDate() {
  if (!BeginForm("date")) return;
  const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
  const int now = CurrentTime();
  const int today = DayOf(ToShown(now));
  // A button for the date and a box for the time
  const auto moment = [&](const char* name, std::string* written, int* time) {
    FormRow(name);
    ImGui::PushID(name);
    const int shown = ToShown(*time);
    int day = DayOf(shown);
    const float width = ImGui::GetContentRegionAvail().x;
    bool changed = DateButton("##day", &day, today, (width - gap) * .64f);
    if (changed) *time = FromShown(day * kDayMinutes + MinuteOf(shown));
    ImGui::SameLine(0.0f, gap);
    changed |= InputTime("##time", written, time);
    ImGui::PopID();
    if (changed) *time = std::max(LimitDay(DayOf(*time)) * kDayMinutes, *time);
    return changed;
  };

  FormRow("Clock");
  int zone = options_.local_time ? 1 : 0;
  const std::string zones = "UTC" + std::string(1, '\0') + "Local time, " +
                            FormatOffset(LocalOffset(Now())) +
                            std::string(2, '\0');
  if (ImGui::Combo("##zone", &zone, zones.c_str())) {
    // An animation of whole days stays one, from midnight to midnight.
    const int start = ToShown(options_.start);
    const int stop = ToShown(options_.stop);
    const bool whole =
        MinuteOf(start) == 0 && MinuteOf(stop) == kDayMinutes - 1;
    options_.local_time = zone == 1;
    if (whole) {
      options_.start = FromShown(start);
      options_.stop = FromShown(stop);
    }
  }
  ImGui::SetItemTooltip(
      "The local time is the one of this computer, also for summer time.");

  int time = Now();
  if (moment("Date", &time_text_, &time)) SetDay(time);
  FormRow("");
  if (ImGui::Button("Now", ImVec2(-1.0f, 0.0f))) SetDay(now);

  // The start and the stop time move each other, and keep the length.
  const int length = options_.stop - options_.start;
  if (moment("Start", &start_text_, &options_.start) &&
      (options_.start > options_.stop ||
       options_.stop - options_.start > kLongest)) {
    options_.stop = options_.start + length;
  }
  if (moment("Stop", &stop_text_, &options_.stop) &&
      (options_.stop < options_.start ||
       options_.stop - options_.start > kLongest)) {
    options_.start = options_.stop - length;
  }
  FormRow("Speed");
  ImGui::Combo("##speed", &options_.speed, kSpeedNames,
               static_cast<int>(std::size(kSpeedNames)));
  ImGui::SetItemTooltip("Of the animation from the start to the stop time");

  FormRow("Sunspots");
  int source = options_.noaa ? 0 : 1;
  if (ImGui::Combo("##source", &source, "From NOAA\0Own number\0")) {
    options_.noaa = source == 0;
  }
  ImGui::SetItemTooltip(
      "The smoothed number (R12) for each month, from NOAA's Space Weather\n"
      "Prediction Center. The program downloads it when it is 6 hours old.");
  if (!options_.noaa) {
    FormRow("Number");
    ImGui::InputInt("##ssn", &options_.circuit.ssn);
    options_.circuit.ssn = std::clamp(options_.circuit.ssn, 1, 311);
    ImGui::SetItemTooltip(
        "The smoothed number (R12) on the old scale that P.533 uses.\n"
        "Multiply numbers published since 2015 by 0.6.");
  }
  ImGui::EndTable();
  if (options_.noaa) DrawSpots();
}

void App::DrawSpots() {
  const auto data = space_weather_.data();
  const std::string error = space_weather_.error();
  const auto spots = data->months.find(MonthOf(options_.day));
  const std::string month = MonthName(options_.circuit.month) +
                            std::string(" ") +
                            std::to_string(options_.circuit.year);
  if (spots != data->months.end()) {
    ImGui::TextWrapped("%s: %.1f %s, R12 %d for P.533", month.c_str(),
                       spots->second.number,
                       spots->second.predicted ? "predicted" : "observed",
                       options_.circuit.ssn);
    ImGui::SetItemTooltip(
        "NOAA uses the scale since 2015. P.533 needs the old one, which is\n"
        "0.6 times that (ITU-R P.371-9).");
  } else if (!space_weather_.running()) {
    ImGui::TextWrapped("NOAA has no number for %s. R12 stays %d.",
                       month.c_str(), options_.circuit.ssn);
  }

  // More about the day, which P.533 doesn't use
  std::string text;
  bool forecast = false;
  const auto add = [&text](const char* format, double value) {
    char part[48];
    std::snprintf(part, sizeof(part), format, value);
    text += (text.empty() ? "" : ", ") + std::string(part);
  };
  if (const auto day = data->days.find(options_.day); day != data->days.end()) {
    if (day->second.flux) add("Solar flux %.0f", *day->second.flux);
    if (day->second.a) add("A %.0f", *day->second.a);
    forecast = day->second.forecast;
  }
  std::optional<double> kp;
  if (const auto now = data->kp.find(Now() - options_.minute % 180);
      now != data->kp.end()) {
    kp = now->second.value;
    forecast = forecast || now->second.forecast;
  } else if (const auto day = data->days.find(options_.day);
             day != data->days.end()) {
    kp = day->second.kp;
  }
  if (kp) add("Kp %.1f", *kp);
  if (!text.empty()) {
    ImGui::TextWrapped("%s%s", text.c_str(), forecast ? " (forecast)" : "");
    ImGui::SetItemTooltip(
        "NOAA's values for this day and time. They don't change the\n"
        "prediction, because P.533 describes the median day of a month.");
    if (kp && *kp >= 4.6) {
      ImGui::PushStyleColor(ImGuiCol_Text, ToColor32(theme().error));
      ImGui::TextWrapped(
          "Geomagnetic storm: the bands can be worse than predicted.");
      ImGui::PopStyleColor();
    }
  }
  if (!error.empty() && !space_weather_.running()) {
    ImGui::PushStyleColor(ImGuiCol_Text, ToColor32(theme().error));
    ImGui::TextWrapped("%s", error.c_str());
    ImGui::PopStyleColor();
  }

  ImGui::BeginDisabled(space_weather_.running());
  if (ImGui::Button(space_weather_.running() ? "Downloading" : "Update")) {
    space_weather_.Download();
  }
  ImGui::EndDisabled();
  if (const auto time = space_weather_.time()) {
    ImGui::SameLine();
    const int shown = ToShown(*time);
    ImGui::TextDisabled("%s %s", FormatDate(DayOf(shown)).c_str(),
                        FormatMinute(MinuteOf(shown)).c_str());
    ImGui::SetItemTooltip("When the data came from NOAA, %s", ZoneName());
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
  if (result != nullptr) {
    const int shown = ToShown(shown_time_.value_or(Now()));
    ImGui::SameLine();
    ImGui::Text("%s, %s, %s %s", BandName(result->mhz).c_str(),
                FormatDate(DayOf(shown)).c_str(),
                FormatMinute(MinuteOf(shown)).c_str(), ZoneName());
  }
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.y -= LegendHeight() + ImGui::GetStyle().ItemSpacing.y;
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const MapView::Clicks clicks =
      map_view_.Draw(size, result, options_.circuit,
                     open_[kProfile] && !options_.slice_to_receiver
                         ? std::optional<Place>(options_.slice)
                         : std::nullopt,
                     Now() / static_cast<double>(kDayMinutes), options_.metric,
                     Colors(), theme(), &camera);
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
  const float font = ImGui::GetFontSize();
  const ImU32 line_color = ToColor32(theme().line);
  const ImU32 cursor = ToColor32(theme().cursor);
  ImGui::Text("Colours: %s for each hour and frequency",
              MetricName(options_.metric));
  ImGui::TextUnformatted("Lines: MUF, the highest frequency that returns");
  ImGui::SetItemTooltip(
      "The maximum usable frequency for this path. It changes from day to "
      "day.\n"
      "Above it, the signal goes through the ionosphere into space. A "
      "frequency\n"
      "below the line for 90%% of the days is the safest choice.");
  DrawKey(KeyMark::kDashes, line_color, "on 10% of days", true);
  DrawKey(KeyMark::kThickLine, line_color, "on 50% of days", false);
  DrawKey(KeyMark::kDots, line_color, "on 90% of days", false);
  char chosen[64];
  std::snprintf(chosen, sizeof(chosen), "Chosen: %g MHz, %s", options_.mhz,
                ShownMinute(options_.minute).c_str());
  DrawKey(KeyMark::kLine, cursor, chosen, false);
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.y = std::max(size.y - LegendHeight() - ImGui::GetStyle().ItemSpacing.y,
                    font * 6.0f);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("chart", size);
  const bool hovered = ImGui::IsItemHovered();
  const bool active = ImGui::IsItemActive();
  if (result == nullptr) return;

  ImDrawList* list = ImGui::GetWindowDrawList();
  const float left = origin.x + font * 3.6f;
  const float right = origin.x + size.x - 2.0f;
  const float top = origin.y + 2.0f;
  const float bottom = origin.y + size.y - font * 2.5f;
  constexpr double kLow = 1.5;
  constexpr double kHigh = 30.5;
  const float column = (right - left) / kHours;
  const auto to_y = [&](double mhz) {
    return bottom -
           static_cast<float>((mhz - kLow) / (kHigh - kLow)) * (bottom - top);
  };
  for (size_t i = 0; i < result->chart.size(); ++i) {
    const float y1 = to_y(result->chart_mhz[i] + .5);
    const float y2 = to_y(result->chart_mhz[i] - .5);
    for (int hour = 0; hour < kHours; ++hour) {
      const Prediction& p = result->chart[i][ColumnHour(hour)];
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
    const std::string text = ColumnLabel(hour);
    list->AddText(ImVec2(left + (hour + .5f) * column -
                             ImGui::CalcTextSize(text.c_str()).x / 2.0f,
                         bottom + 2.0f),
                  Muted(1.0f), text.c_str());
  }
  list->AddRect(ImVec2(left, top), ImVec2(right, bottom), Muted(.5f));
  const std::string axis = std::string("Hour, ") + ZoneName();
  list->AddText(ImVec2((left + right - ImGui::CalcTextSize(axis.c_str()).x) / 2,
                       bottom + font * 1.25f),
                Muted(1.0f), axis.c_str());
  list->AddText(ImVec2(origin.x, bottom - font), Muted(1.0f), "MHz");

  // The MUF doesn't depend on the frequency of the prediction. Above the chart,
  // the lines leave it.
  const auto muf = [&](float Prediction::* member) {
    std::vector<ImVec2> points;
    for (int hour = 0; hour < kHours; ++hour) {
      const Prediction& p = result->chart[0][ColumnHour(hour)];
      if (!p.valid || p.*member <= 0.0f) continue;
      points.push_back(ImVec2(left + (hour + .5f) * column, to_y(p.*member)));
    }
    return points;
  };
  const std::vector<ImVec2> lines[] = {muf(&Prediction::muf_high),
                                       muf(&Prediction::muf),
                                       muf(&Prediction::muf_low)};
  list->PushClipRect(ImVec2(left, top), ImVec2(right, bottom), true);
  for (const auto& points : lines) {
    const float width = (&points == &lines[1] ? 4.4f : 3.6f) * scale_;
    list->AddPolyline(points.data(), static_cast<int>(points.size()),
                      ToColor32(theme().halo, 170), width);
  }
  DrawBrokenLine(list, lines[0], KeyMark::kDashes, line_color, 1.6f * scale_);
  DrawBrokenLine(list, lines[2], KeyMark::kDots, line_color, 1.8f * scale_);
  list->AddPolyline(lines[1].data(), static_cast<int>(lines[1].size()),
                    line_color, 2.6f * scale_);
  list->PopClipRect();

  // The chosen hour and frequency
  const float x = left + static_cast<float>(ColumnOf(options_.minute)) * column;
  list->AddRect(ImVec2(x, top), ImVec2(std::min(x + column, right), bottom),
                cursor, 0.0f, 0, 1.6f * scale_);
  const float y = to_y(options_.mhz);
  list->AddLine(ImVec2(left, y), ImVec2(right, y), cursor, 1.6f * scale_);

  // Each label goes where it covers the least.
  struct Box {
    ImVec2 low, high;
  };
  std::vector<Box> labels;
  const float gap = 3.0f * scale_;
  const auto label = [&](const char* text, const std::vector<ImVec2>& anchors,
                         ImU32 color) {
    const ImVec2 area = ImGui::CalcTextSize(text);
    std::optional<Box> best;
    float least = 1e9f;
    for (const ImVec2 anchor : anchors) {
      for (const bool above : {true, false}) {
        const float label_x = anchor.x - area.x / 2.0f;
        const float label_y =
            above ? anchor.y - area.y - 2.0f * gap : anchor.y + 2.0f * gap;
        const Box box = {
            ImVec2(label_x - gap, label_y - gap / 2.0f),
            ImVec2(label_x + area.x + gap, label_y + area.y + gap / 2.0f)};
        if (box.low.x < left || box.high.x > right || box.low.y < top ||
            box.high.y > bottom) {
          continue;
        }
        float cost = above ? 0.0f : .5f;
        for (const Box& other : labels) {
          if (box.low.x < other.high.x && box.high.x > other.low.x &&
              box.low.y < other.high.y && box.high.y > other.low.y) {
            cost += 100.0f;
          }
        }
        if (box.low.y < y && box.high.y > y) cost += 20.0f;
        if (box.low.x < x + column && box.high.x > x) cost += 10.0f;
        for (const auto& points : lines) {
          for (size_t i = 0; i + 1 < points.size(); ++i) {
            for (float share = 0.0f; share < 1.0f; share += .125f) {
              const float px =
                  points[i].x + (points[i + 1].x - points[i].x) * share;
              const float py =
                  points[i].y + (points[i + 1].y - points[i].y) * share;
              if (px > box.low.x && px < box.high.x && py > box.low.y &&
                  py < box.high.y) {
                cost += 3.0f;
              }
            }
          }
        }
        if (cost < least) {
          least = cost;
          best = box;
        }
      }
    }
    if (!best) return;
    labels.push_back(*best);
    DrawOutlined(list, ImVec2(best->low.x + gap, best->low.y + gap / 2.0f),
                 color, ToColor32(theme().window, 215), text);
  };
  std::vector<ImVec2> along;  // The line of the chosen frequency
  for (int hour = 0; hour < kHours; ++hour) {
    along.push_back(ImVec2(left + (hour + .5f) * column, y));
  }
  std::snprintf(chosen, sizeof(chosen), "%g MHz", options_.mhz);
  label(chosen, along, ToColor32(theme().text));
  label("MUF 50%", lines[1], ToColor32(theme().text));
  label("MUF 10%", lines[0], ToColor32(theme().text));
  label("MUF 90%", lines[2], ToColor32(theme().text));

  const ImVec2 mouse = ImGui::GetIO().MousePos;
  if ((hovered || active) && mouse.x >= left && mouse.x < right &&
      mouse.y >= top && mouse.y <= bottom) {
    const int hour = ColumnHour(
        std::clamp(static_cast<int>((mouse.x - left) / column), 0, 23));
    const double mhz = std::clamp(
        kLow + (bottom - mouse.y) / (bottom - top) * (kHigh - kLow), 1.6, 30.0);
    if (active) {
      SetHour(hour);
      options_.mhz = std::round(mhz * 10.0) / 10.0;
    }
    const int row = std::clamp(static_cast<int>(std::lround(mhz)) - 2, 0,
                               static_cast<int>(result->chart.size()) - 1);
    const Prediction& p = result->chart[row][hour];
    if (p.valid) {
      ImGui::SetTooltip(
          "%s %s, %.0f MHz\nSNR %.0f dB, reliability %.0f%%\n%s, %s\n"
          "Open modes: %s\nMUF %.1f MHz",
          ShownMinute(hour * 60).c_str(), ZoneName(), result->chart_mhz[row],
          p.snr, p.reliability, FormatField(p.field).c_str(),
          FormatSUnits(p.power).c_str(), OpenModes(p, result->circuit), p.muf);
    }
  }
  DrawLegend(options_.metric, Colors());
}

void App::DrawBands() {
  const auto result = engine_.path_result();
  if (result == nullptr) return;
  const std::vector<double>& bands = result->band_mhz;
  ImGui::Text("%s by hour, %s. Click a cell to choose it.",
              MetricName(options_.metric), ZoneName());
  constexpr ImGuiTableFlags kFlags =
      ImGuiTableFlags_BordersInner | ImGuiTableFlags_SizingStretchSame |
      ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoPadInnerX |
      ImGuiTableFlags_NoPadOuterX;
  if (!ImGui::BeginTable("bands", kHours + 1, kFlags)) return;
  ImGui::TableSetupScrollFreeze(1, 1);
  ImGui::TableSetupColumn("Band", ImGuiTableColumnFlags_WidthFixed,
                          ImGui::GetFontSize() * 4.6f);
  for (int hour = 0; hour < kHours; ++hour) {
    ImGui::TableSetupColumn(ColumnLabel(hour).c_str());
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
    for (int column = 0; column < kHours; ++column) {
      const int hour = ColumnHour(column);
      ImGui::TableNextColumn();
      const Prediction& p = result->bands[i][hour];
      const ImVec2 cell = ImGui::GetCursorScreenPos();
      const float width = ImGui::GetContentRegionAvail().x;
      const float height = ImGui::GetFontSize() * 1.7f;
      ImGui::PushID(hour);
      if (ImGui::InvisibleButton("cell",
                                 ImVec2(std::max(width, 1.0f), height))) {
        SetHour(hour);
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
            "%s (%g MHz), %s %s\nSNR %.0f dB, reliability %.0f%%\n%s, "
            "%s\nOpen modes: %s",
            name.c_str(), bands[i], ShownMinute(hour * 60).c_str(), ZoneName(),
            p.snr, p.reliability, FormatField(p.field).c_str(),
            FormatSUnits(p.power).c_str(), OpenModes(p, result->circuit));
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
    const std::string text = ColumnLabel(hour);
    list->AddText(
        ImVec2(at(hour, low).x - ImGui::CalcTextSize(text.c_str()).x / 2.0f,
               bottom + 3.0f),
        Muted(1.0f), text.c_str());
  }
  const ImU32 line = ToColor32(theme().series);
  ImVec2 points[kHours];
  for (int hour = 0; hour < kHours; ++hour) {
    points[hour] = at(hour, day_[ColumnHour(hour)].snr);
    if (hour == 0) continue;
    const Prediction& p = day_[ColumnHour(hour - 1)];
    const Prediction& q = day_[ColumnHour(hour)];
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
  const float now = at(ColumnOf(options_.minute), 0.0f).x;
  list->AddLine(ImVec2(now, top), ImVec2(now, bottom),
                ToColor32(theme().cursor), 1.6f * scale_);

  const float mouse = ImGui::GetIO().MousePos.x;
  const int hour = ColumnHour(std::clamp(
      static_cast<int>(std::lround((mouse - left) / (right - left) * 23.0f)), 0,
      23));
  if (ImGui::IsItemActive()) SetHour(hour);
  if (ImGui::IsItemHovered()) {
    const Prediction& p = day_[hour];
    ImGui::SetTooltip(
        "%s %s\nSNR %.0f dB (%.0f to %.0f dB on 80%% of days)\n"
        "Reliability %.0f%%",
        ShownMinute(hour * 60).c_str(), ZoneName(), p.snr, p.snr_low,
        p.snr_high, p.reliability);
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
  ImGui::Text("%s at %s %s", BandName(details_mhz_).c_str(),
              ShownMinute(details_minute_).c_str(), ZoneName());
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
  std::snprintf(title, sizeof(title), "Hops at %s",
                ShownMinute((details_minute_ + 30) / 60 % kHours * 60).c_str());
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
        "%.0f km at %.0f°, %s, %s %s", result->km, result->bearing,
        MonthName(result->circuit.month),
        ShownMinute(static_cast<int>(std::lround(result->hour * 60.0))).c_str(),
        ZoneName());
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
