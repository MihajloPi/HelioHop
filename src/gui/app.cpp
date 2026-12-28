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
      "Settings", "Map", "Frequency and hour", "Bands", "Hours", "Details"};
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
  } else if (key == "hour") {
    o.hour = whole(23);
  } else if (key == "metric") {
    o.metric = static_cast<Metric>(whole(kMetrics - 1));
  } else if (key == "style") {
    o.theme = whole(kThemes - 1);
  } else if (key == "scale") {
    o.palette = static_cast<int>(within(-1, kPalettes - 1));
  } else if (key == "effects") {
    o.effects = number != 0.0;
  } else if (key == "band_set") {
    o.band_set = static_cast<BandSet>(whole(2));
  } else if (key == "own_mhz") {
    o.own_mhz = text;
  } else if (key == "globe") {
    o.camera.globe = number != 0.0;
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
  out->appendf("mhz=%g\nhour=%d\nmetric=%d\nstyle=%d\nscale=%d\neffects=%d\n",
               o.mhz, o.hour, static_cast<int>(o.metric), o.theme, o.palette,
               o.effects);
  out->appendf("band_set=%d\nown_mhz=%s\nglobe=%d\n",
               static_cast<int>(o.band_set), o.own_mhz.c_str(), o.camera.globe);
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

std::vector<std::pair<std::string, double>> App::Bands() const {
  std::vector<std::pair<std::string, double>> bands;
  if (options_.band_set == BandSet::kAmateur) {
    for (const Band& band : kAmateur) bands.emplace_back(band.name, band.mhz);
  } else if (options_.band_set == BandSet::kBroadcast) {
    for (const Band& band : kBroadcast) bands.emplace_back(band.name, band.mhz);
  } else {
    for (const double mhz : ParseFrequencies(options_.own_mhz)) {
      char name[32];
      std::snprintf(name, sizeof(name), "%g", mhz);
      bands.emplace_back(name, mhz);
    }
  }
  return bands;
}

bool App::Busy() const {
  return engine_.path_task().running() || engine_.map_task().running() ||
         playing_ || !path_asked_ || !map_asked_ ||
         path_circuit_ != options_.circuit ||
         map_circuit_ != options_.circuit || map_mhz_ != options_.mhz ||
         map_hour_ != options_.hour;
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
  UpdateGround(options_.circuit.tx, options_.tx_ground, true,
               &options_.circuit.tx_antenna);
  UpdateGround(options_.circuit.rx, options_.rx_ground, false,
               &options_.circuit.rx_antenna);
  // While the user moves a slider, let each calculation finish. The newest
  // values come next.
  const Circuit& circuit = options_.circuit;
  if (!details_asked_ || details_circuit_ != circuit ||
      details_mhz_ != options_.mhz || details_hour_ != options_.hour) {
    if (!details_asked_ || details_circuit_ != circuit ||
        details_mhz_ != options_.mhz) {
      day_ = engine_.GetDay(circuit, options_.mhz);
    }
    details_ = engine_.GetDetails(circuit, options_.mhz, options_.hour);
    details_asked_ = true;
    details_circuit_ = circuit;
    details_mhz_ = options_.mhz;
    details_hour_ = options_.hour;
  }
  if (!engine_.path_task().running()) {
    std::vector<double> bands;
    for (const auto& [name, mhz] : Bands()) bands.push_back(mhz);
    if (!path_asked_ || path_circuit_ != circuit || path_bands_ != bands) {
      path_asked_ = true;
      path_circuit_ = circuit;
      path_bands_ = bands;
      engine_.StartPath(circuit, bands);
    }
  }
  if (open_[kMap] && !engine_.map_task().running()) {
    if (playing_ && map_asked_ && map_hour_ == options_.hour) {
      static double next = 0.0;
      if (ImGui::GetTime() >= next) {
        next = ImGui::GetTime() + .4;
        options_.hour = (options_.hour + 1) % kHours;
      }
    }
    // The map doesn't depend on the receiver, only on its antenna.
    Circuit old = map_circuit_;
    old.rx = circuit.rx;
    if (!map_asked_ || old != circuit || map_mhz_ != options_.mhz ||
        map_hour_ != options_.hour) {
      engine_.StartMap(circuit, options_.mhz, options_.hour);
    }
    map_asked_ = true;
    map_mhz_ = options_.mhz;
    map_hour_ = options_.hour;
    map_circuit_ = circuit;
  } else if (!open_[kMap]) {
    playing_ = false;
    map_asked_ = true;
    map_circuit_ = circuit;
    map_mhz_ = options_.mhz;
    map_hour_ = options_.hour;
    // Calculate again when the window opens.
    map_circuit_.year = 0;
  }
}

// ---- Windows
// -----------------------------------------------------------------

void App::DrawMenu() {
  if (!ImGui::BeginMainMenuBar()) return;
  if (ImGui::BeginMenu("Windows")) {
    for (int i = 0; i < kWindows; ++i) {
      ImGui::MenuItem(WindowName(i), nullptr, &open_[i]);
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Reset the layout")) reset_layout_ = true;
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Style")) {
    for (int i = 0; i < kThemes; ++i) {
      if (ImGui::MenuItem(GetTheme(i).name, nullptr, options_.theme == i)) {
        options_.theme = i;
        style_changed_ = true;
      }
    }
    ImGui::Separator();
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
    ImGui::MenuItem("Screen effects", nullptr, &options_.effects,
                    theme().scan_lines);
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Results")) {
    if (ImGui::MenuItem("Copy the table of bands", nullptr, false,
                        engine_.path_result() != nullptr)) {
      CopyBands();
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Data")) {
    if (ImGui::MenuItem("ITU map of the ground...")) show_ground_map_ = true;
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("About")) {
    ImGui::Text("ITURHFProp %s", P533Version());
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
  ScaleLayout(dockspace);
  ImGui::DockSpaceOverViewport(dockspace, ImGui::GetMainViewport());

  using Draw = void (App::*)();
  constexpr Draw kDraw[kWindows] = {&App::DrawSettings, &App::DrawMap,
                                    &App::DrawChart,    &App::DrawBands,
                                    &App::DrawDay,      &App::DrawDetails};
  Calculate();
  const Options before = options_;
  for (int i = 0; i < kWindows; ++i) {
    if (!open_[i]) continue;
    if (ImGui::Begin(WindowName(i), &open_[i])) (this->*kDraw[i])();
    ImGui::End();
  }
  if (show_ground_map_) DrawGroundMap();
  if (before.tx_ground != options_.tx_ground ||
      before.rx_ground != options_.rx_ground ||
      before.circuit != options_.circuit || before.mhz != options_.mhz ||
      before.hour != options_.hour || before.metric != options_.metric ||
      before.camera.globe != options_.camera.globe ||
      before.camera.lng != options_.camera.lng ||
      before.camera.zoom != options_.camera.zoom ||
      before.own_mhz != options_.own_mhz ||
      before.band_set != options_.band_set) {
    ImGui::MarkIniSettingsDirty();
  }
}

void App::DrawStation(const char* label, std::string* text, Place* place,
                      AntennaChoice* antenna, GroundKind* ground) {
  ImGui::PushID(label);
  ImGui::SeparatorText(label);
  if (ImGui::InputText("Location", text)) {
    if (const auto parsed = ParsePlace(*text)) *place = *parsed;
  }
  ImGui::SetItemTooltip(
      "A locator like JN36bf, or latitude and longitude like 46.22, 6.13.");
  if (ParsePlace(*text)) {
    ImGui::TextDisabled("%s  %s", ToLocator(*place).c_str(),
                        FormatPlace(*place).c_str());
  } else {
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ToColor32(theme().error)),
                       "Not a locator or coordinates");
  }
  int kind = static_cast<int>(antenna->kind);
  if (ImGui::Combo("Antenna", &kind, kAntennaNames, kAntennaKinds)) {
    antenna->kind = static_cast<AntennaKind>(kind);
  }
  if (antenna->kind == AntennaKind::kDipole ||
      antenna->kind == AntennaKind::kYagi) {
    InputNumber("Height (m)", &antenna->height, 1.0, 200.0, "%g");
  } else if (antenna->kind == AntennaKind::kFile) {
    ImGui::InputText("File", &antenna->file,
                     ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SetItemTooltip(
        "The full path of a VOACAP type 13 file. Press Enter to load it.");
  }
  if (NeedsGround(antenna->kind)) {
    if (ImGui::BeginCombo("Ground", GroundName(*ground))) {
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
    if (*ground == GroundKind::kMap) {
      if (ground_maps_.map() == nullptr) {
        ImGui::TextDisabled("No map yet, so average ground");
        ImGui::SameLine();
        if (ImGui::SmallButton("Get it")) show_ground_map_ = true;
      } else if (antenna->ground == GetGround(GroundKind::kSea)) {
        ImGui::TextDisabled("Sea water at this place");
      } else {
        ImGui::TextDisabled("%g mS/m at this place",
                            antenna->ground.conductivity);
      }
    }
  }
  ImGui::PopID();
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

void App::DrawSettings() {
  Circuit& c = options_.circuit;
  ImGui::PushItemWidth(-ImGui::CalcTextSize("Frequency (MHz)  ").x);
  if (const std::string error = engine_.error(); !error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(
                                             ToColor32(theme().error)));
    ImGui::TextWrapped("%s", error.c_str());
    ImGui::PopStyleColor();
  }

  ImGui::SeparatorText("Time and frequency");
  ImGui::SliderInt("Hour (UTC)", &options_.hour, 0, 23, "%02d:00",
                   ImGuiSliderFlags_AlwaysClamp);
  ImGui::Combo("Month", &c.month, kMonths, 12);
  double mhz = options_.mhz;
  if (InputNumber("Frequency (MHz)", &mhz, 1.6, 30.0, "%.3f")) {
    options_.mhz = mhz;
  }
  if (ImGui::BeginCombo("Band", "Choose")) {
    for (const auto& [name, band] : Bands()) {
      const std::string text = name + (options_.band_set == BandSet::kOwn
                                           ? " MHz"
                                           : "  " + std::to_string(band).substr(
                                                        0, band < 10 ? 5 : 6));
      if (ImGui::Selectable(text.c_str(), band == options_.mhz)) {
        options_.mhz = band;
      }
    }
    ImGui::EndCombo();
  }
  ImGui::InputInt("Sunspot number", &c.ssn);
  c.ssn = std::clamp(c.ssn, 1, 311);
  ImGui::SetItemTooltip(
      "The smoothed number (R12) on the old scale that P.533 uses.\n"
      "Multiply numbers published since 2015 by 0.6.");
  int year = c.year;
  if (ImGui::InputInt("Year", &year)) c.year = std::clamp(year, 1900, 2100);

  DrawStation("Transmitter", &options_.tx_text, &c.tx, &c.tx_antenna,
              &options_.tx_ground);
  if (IsDirectional(c.tx_antenna.kind)) {
    ImGui::Checkbox("Turns towards the receiver", &c.tx_turns);
    if (!c.tx_turns) {
      InputNumber("Direction (°)", &c.tx_heading, 0.0, 360.0, "%g");
    }
  }
  InputNumber("Power (W)", &c.watts, 1.0, 1e6, "%g");

  DrawStation("Receiver", &options_.rx_text, &c.rx, &c.rx_antenna,
              &options_.rx_ground);
  const char* noise = kNoises[0].name;
  for (const Noise& item : kNoises) {
    if (item.value == c.noise) noise = item.name;
  }
  if (ImGui::BeginCombo("Noise", noise)) {
    for (const Noise& item : kNoises) {
      if (ImGui::Selectable(item.name, item.value == c.noise)) {
        c.noise = item.value;
      }
    }
    ImGui::EndCombo();
  }

  ImGui::SeparatorText("Signal");
  const char* signal = "Own values";
  for (const SignalMode& mode : kSignalModes) {
    if (mode.bandwidth == c.bandwidth && mode.snr == c.snr_needed) {
      signal = mode.name;
    }
  }
  if (ImGui::BeginCombo("Mode", signal)) {
    for (const SignalMode& mode : kSignalModes) {
      if (ImGui::Selectable(mode.name, mode.name == signal)) {
        c.bandwidth = mode.bandwidth;
        c.snr_needed = mode.snr;
      }
    }
    ImGui::EndCombo();
  }
  InputNumber("Bandwidth (Hz)", &c.bandwidth, 1.0, 1e5, "%g");
  InputNumber("SNR needed (dB)", &c.snr_needed, -30.0, 100.0, "%g");
  ImGui::Checkbox("Long path", &c.long_path);

  ImGui::SeparatorText("Bands");
  int set = static_cast<int>(options_.band_set);
  ImGui::Combo("List", &set, "Amateur\0Shortwave broadcast\0My frequencies\0");
  options_.band_set = static_cast<BandSet>(set);
  if (options_.band_set == BandSet::kOwn) {
    ImGui::InputText("MHz", &options_.own_mhz);
    ImGui::SetItemTooltip("From 1.6 to 30 MHz, with commas between them.");
  }
  ImGui::PopItemWidth();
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
  if (ImGui::RadioButton("Flat", !options_.camera.globe)) {
    options_.camera.globe = false;
    options_.camera.zoom = 1.0;
  }
  ImGui::SameLine();
  if (ImGui::RadioButton("Globe", options_.camera.globe)) {
    options_.camera.globe = true;
    options_.camera.zoom = 1.0;
    options_.camera.lat = options_.circuit.tx.lat;
    options_.camera.lng = options_.circuit.tx.lng;
  }
  ImGui::SameLine();
  if (ImGui::Button(playing_ ? "Stop" : "Play the day")) playing_ = !playing_;

  const auto result = engine_.map_result();
  const int hour = result != nullptr ? result->hour : options_.hour;
  ImGui::SameLine();
  if (result != nullptr) {
    ImGui::Text("%.3f MHz, %s, %02d:00 UTC", result->mhz,
                kMonths[result->circuit.month], hour);
  }
  ImVec2 size = ImGui::GetContentRegionAvail();
  size.y -= LegendHeight() + ImGui::GetStyle().ItemSpacing.y;
  Circuit shown = options_.circuit;
  if (result != nullptr) shown.month = result->circuit.month;
  const MapView::Clicks clicks =
      map_view_.Draw(size, result, shown, hour, options_.metric, Colors(),
                     theme(), &options_.camera);
  if (clicks.tx) {
    options_.circuit.tx = *clicks.tx;
    options_.tx_text = ToLocator(*clicks.tx);
    options_.circuit.tx = *ParsePlace(options_.tx_text);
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
  const float x = left + options_.hour * column;
  list->AddRect(ImVec2(x, top), ImVec2(x + column, bottom),
                ToColor32(theme().cursor), 0.0f, 0, 1.6f * scale_);
  const float y = to_y(options_.mhz);
  list->AddLine(ImVec2(left, y), ImVec2(right, y), ToColor32(theme().cursor),
                1.6f * scale_);

  const ImVec2 mouse = ImGui::GetIO().MousePos;
  if ((hovered || active) && mouse.x >= left && mouse.x < right &&
      mouse.y >= top && mouse.y <= bottom) {
    const int hour =
        std::clamp(static_cast<int>((mouse.x - left) / column), 0, 23);
    const double mhz = std::clamp(
        kLow + (bottom - mouse.y) / (bottom - top) * (kHigh - kLow), 1.6, 30.0);
    if (active) {
      options_.hour = hour;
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
  const auto bands = Bands();
  if (bands.empty()) {
    ImGui::TextWrapped("Enter your frequencies in the settings.");
    return;
  }
  if (result == nullptr || result->bands.size() != bands.size()) return;
  ImGui::Text("%s by hour UTC. Click a cell to choose it.",
              MetricName(options_.metric));
  constexpr ImGuiTableFlags kFlags =
      ImGuiTableFlags_BordersInner | ImGuiTableFlags_SizingStretchSame |
      ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoPadInnerX |
      ImGuiTableFlags_NoPadOuterX;
  if (!ImGui::BeginTable("bands", kHours + 1, kFlags)) return;
  ImGui::TableSetupScrollFreeze(1, 1);
  ImGui::TableSetupColumn("Band", ImGuiTableColumnFlags_WidthFixed,
                          ImGui::GetFontSize() * 3.4f);
  for (int hour = 0; hour < kHours; ++hour) {
    ImGui::TableSetupColumn(std::to_string(hour).c_str());
  }
  ImGui::TableHeadersRow();
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * .82f);
  for (size_t i = 0; i < bands.size(); ++i) {
    ImGui::TableNextRow(0, ImGui::GetFontSize() * 1.7f);
    ImGui::TableNextColumn();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(bands[i].first.c_str());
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
        options_.hour = hour;
        options_.mhz = bands[i].second;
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
      if (hour == options_.hour && bands[i].second == options_.mhz) {
        list->AddRect(cell, ImVec2(cell.x + width, cell.y + height),
                      ImGui::GetColorU32(ImGuiCol_Text), 0.0f, 0,
                      2.0f * scale_);
      }
      if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "%s (%g MHz), %02d:00 UTC\nSNR %.0f dB, reliability %.0f%%\n%s, "
            "%s\nOpen modes: %s",
            bands[i].first.c_str(), bands[i].second, hour, p.snr, p.reliability,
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
  const auto at = [&](int hour, float value) {
    return ImVec2(left + (right - left) * hour / 23.0f,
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
  const float now = at(options_.hour, 0.0f).x;
  list->AddLine(ImVec2(now, top), ImVec2(now, bottom),
                ToColor32(theme().cursor), 1.6f * scale_);

  const float mouse = ImGui::GetIO().MousePos.x;
  const int hour = std::clamp(
      static_cast<int>(std::lround((mouse - left) / (right - left) * 23.0f)), 0,
      23);
  if (ImGui::IsItemActive()) options_.hour = hour;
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
        "There is no prediction. The stations must be at least 10 km apart.");
    return;
  }
  ImGui::Text("%.3f MHz at %02d:00 UTC", details_mhz_, details_hour_);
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
  ImGui::SeparatorText("Hops");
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
