#include "shell.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>

#include "choices.h"
#include "picture.h"

namespace shell {
namespace {

using gui::AntennaChoice;
using gui::AntennaKind;
using gui::Circuit;
using gui::Date;
using gui::Day;
using gui::GroundKind;
using gui::kDayMinutes;
using gui::kHours;
using gui::Metric;
using gui::Prediction;

// The text for a person who typed something wrong
struct Mistake : std::runtime_error {
  using std::runtime_error::runtime_error;
};

constexpr const char* kAntennaWords[] = {"dipole", "yagi", "vertical",
                                         "isotropic", "file"};
constexpr const char* kGroundWords[] = {"poor", "average", "good", "sea",
                                        "map"};
constexpr const char* kMetricWords[] = {"reliability", "snr", "field", "s",
                                        "modes"};
constexpr const char* kModeWords[] = {"ssb", "cw", "rtty", "ft8", "am"};

std::string Lower(std::string text) {
  for (char& c : text) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  }
  return text;
}

void Print(const std::string& text) { std::fputs(text.c_str(), stdout); }

template <typename... Values>
std::string Format(const char* pattern, Values... values) {
  char text[256];
  std::snprintf(text, sizeof(text), pattern, values...);
  return text;
}

// Text with a width in characters. A UTF-8 character can be several bytes.
std::string Pad(const std::string& text, int width, bool right = false) {
  int length = 0;
  for (const char c : text) length += (c & 0xc0) != 0x80 ? 1 : 0;
  const std::string space(std::max(0, width - length), ' ');
  return right ? space + text : text + space;
}

std::optional<double> ToNumber(const std::string& text) {
  char* end = nullptr;
  const double number = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' || !std::isfinite(number)) return {};
  return number;
}

double NumberWithin(const std::vector<std::string>& words, size_t index,
                    double low, double high, const char* what) {
  const auto number =
      index < words.size() ? ToNumber(words[index]) : std::optional<double>();
  if (!number || *number < low || *number > high) {
    throw Mistake(
        Format("%s must be a number from %.10g to %.10g.", what, low, high));
  }
  return *number;
}

// Returns the index of a word in a list.
template <size_t kCount>
int Choose(const std::vector<std::string>& words, size_t index,
           const char* const (&choices)[kCount], const char* what) {
  if (index < words.size()) {
    for (size_t i = 0; i < kCount; ++i) {
      if (Lower(words[index]) == choices[i]) return static_cast<int>(i);
    }
  }
  std::string text = std::string(what) + " can be";
  for (size_t i = 0; i < kCount; ++i) {
    text += std::string(i == 0            ? " "
                        : i + 1 == kCount ? " or "
                                          : ", ") +
            choices[i];
  }
  throw Mistake(text + ".");
}

// Reads 40, 40m, bc31, bc31m or a frequency like 14.074, 14.0 or 14MHz. A whole
// number that is also an amateur band means the band.
std::optional<double> ParseBand(const std::string& word) {
  std::string text = Lower(word);
  const bool broadcast = text.rfind("bc", 0) == 0;
  if (broadcast) text.erase(0, 2);
  const auto ends = [&](const std::string& end) {
    if (text.size() <= end.size() ||
        text.compare(text.size() - end.size(), end.size(), end) != 0) {
      return false;
    }
    text.erase(text.size() - end.size());
    return true;
  };
  const bool mhz = ends("mhz");
  const bool metres = !mhz && ends("m");
  const auto number = ToNumber(text);
  if (!number) return {};
  const auto find = [&](const auto& bands) -> std::optional<double> {
    for (const gui::Band& band : bands) {
      if (std::atof(band.name) == *number) return band.mhz;
    }
    return {};
  };
  if (broadcast) return find(gui::kBroadcast);
  if (!mhz && text.find('.') == std::string::npos) {
    if (const auto band = find(gui::kAmateur)) return band;
  }
  if (metres || *number < 1.6 || *number > 30.0) return {};
  return number;
}

std::string BandHelp(const std::string& word) {
  return "\"" + word +
         "\" isn't a band or a frequency. Write 40 or 40m for an amateur "
         "band,\n"
         "bc31 for a broadcast band, or MHz from 1.6 to 30, like 14.074.";
}

std::string BandWord(double mhz) {
  // Enough digits for a frequency to the Hz
  std::string text = Format("%.6f", mhz);
  while (text.back() == '0' && text[text.size() - 2] != '.') text.pop_back();
  return text;
}

std::string AntennaText(const AntennaChoice& antenna, GroundKind ground) {
  std::string text = gui::kAntennaNames[static_cast<int>(antenna.kind)];
  if (antenna.kind == AntennaKind::kDipole ||
      antenna.kind == AntennaKind::kYagi) {
    text += Format(", %g m high", antenna.height);
  }
  if (antenna.kind == AntennaKind::kFile) text += " " + antenna.file;
  if (gui::NeedsGround(antenna.kind)) {
    text += std::string(", ground: ") + gui::GroundName(ground);
  }
  return text;
}

}  // namespace

std::vector<std::string> Split(const std::string& line) {
  std::istringstream stream(line);
  std::vector<std::string> words;
  for (std::string word; stream >> word;) words.push_back(word);
  return words;
}

Shell::Shell(Terminal* terminal, const std::string& data_folder,
             const std::string& ground_path, const std::string& noaa_folder)
    : terminal_(terminal),
      engine_(data_folder),
      ground_maps_(ground_path,
                   data_folder.empty()
                       ? ""
                       : data_folder + "GroundConductivity/gc_mf.json"),
      space_weather_(noaa_folder) {}

const std::vector<Shell::Command>& Shell::Commands() {
  static const std::vector<Command> commands = {
      {"setup", "", "Asks for the most important settings", &Shell::DoSetup},
      {"tx", "PLACE", "The transmitter: KN03xh, or 43.32, 21.90", &Shell::DoTx},
      {"rx", "PLACE", "The receiver", &Shell::DoRx},
      {"power", "WATTS", "The power of the transmitter", &Shell::DoPower},
      {"antenna", "tx|rx KIND [HEIGHT]",
       "dipole, yagi, vertical, isotropic, or file PATH", &Shell::DoAntenna},
      {"heading", "receiver|DEGREES", "Where the transmitting antenna points",
       &Shell::DoHeading},
      {"ground", "tx|rx KIND", "poor, average, good, sea or map",
       &Shell::DoGround},
      {"noise", "KIND", "city, residential, rural, quiet rural, quiet, noisy",
       &Shell::DoNoise},
      {"mode", "NAME", "What you listen to: ssb, cw, rtty, ft8 or am",
       &Shell::DoMode},
      {"bandwidth", "HZ", "Instead of the one of the mode",
       &Shell::DoBandwidth},
      {"snr", "DB", "The SNR you need, instead of the one of the mode",
       &Shell::DoSnr},
      {"path", "short|long", "The way around the Earth", &Shell::DoPath},
      {"bands", "BAND...", "For example: 40 20 bc31 14.074", &Shell::DoBands},
      {"date", "YYYY-MM-DD", "The date", &Shell::DoDate},
      {"time", "HH:MM", "The time", &Shell::DoTime},
      {"now", "", "The current date and time", &Shell::DoNow},
      {"clock", "utc|local", "The time zone for typing and reading times",
       &Shell::DoClock},
      {"sunspots", "noaa|NUMBER", "From NOAA, or your own R12 (old scale)",
       &Shell::DoSunspots},
      {"show", "", "Shows the settings", &Shell::DoShow},
      {"hour", "", "All bands at the chosen time", &Shell::DoHour},
      {"table", "[VALUE]", "All bands through the day", &Shell::DoTable},
      {"day", "[BAND]", "One band through the day", &Shell::DoDay},
      {"hops", "[BAND]", "The hops at the chosen time", &Shell::DoHops},
      {"map", "[BAND] [VALUE]", "The coverage of the world", &Shell::DoMap},
      {"export", "FILE.csv", "Writes all bands and hours to a file",
       &Shell::DoExport},
      {"update", "", "Downloads NOAA's data now", &Shell::DoUpdate},
      {"groundmap", "[download|import FILE]", "ITU's map of the ground",
       &Shell::DoGroundMap},
      {"color", "on|off", "Colours in the tables and the map", &Shell::DoColor},
      {"help", "[COMMAND]", "This list", &Shell::DoHelp},
      {"quit", "", "Saves the settings and ends", &Shell::DoQuit},
  };
  return commands;
}

bool Shell::Run(const std::string& line) {
  const size_t start = line.find_first_not_of(" \t\r\n");
  if (start == std::string::npos || line[start] == '#') return true;
  const std::string text =
      line.substr(start, line.find_last_not_of(" \t\r\n") - start + 1);
  Words words = Split(text);
  std::string name = Lower(words[0]);
  if (name == "exit") name = "quit";
  if (name == "?") name = "help";
  words.erase(words.begin());
  const size_t space = text.find_first_of(" \t");
  const std::string rest =
      space == std::string::npos
          ? ""
          : text.substr(text.find_first_not_of(" \t", space));

  // The start of a name is enough if only one command has it.
  std::vector<const Command*> found;
  for (const Command& command : Commands()) {
    if (name == command.name) {
      found = {&command};
      break;
    }
    if (std::string(command.name).rfind(name, 0) == 0)
      found.push_back(&command);
  }
  std::string problem;
  if (found.size() == 1) {
    try {
      (this->*found[0]->run)(words, rest);
      std::fflush(stdout);
      return true;
    } catch (const Mistake& mistake) {
      problem = mistake.what();
    }
  } else if (found.empty()) {
    problem = "There is no command \"" + name + "\". Write help for the list.";
  } else {
    problem = "\"" + name + "\" can be";
    for (const Command* command : found) {
      problem += std::string(" ") + command->name;
    }
    problem += ".";
  }
  std::fflush(stdout);
  std::fprintf(stderr, "%s\n", problem.c_str());
  return false;
}

// ---- Settings
// ----------------------------------------------------------------

void Shell::SetPlace(bool tx, const std::string& text) {
  const auto place = gui::ParsePlace(text);
  if (!place) {
    throw Mistake(
        "Write a locator like KN03xh, or latitude and longitude like 43.32, "
        "21.90.");
  }
  (tx ? circuit_.tx : circuit_.rx) = *place;
  (tx ? tx_text_ : rx_text_) = text;
}

void Shell::DoPower(const Words& words, const std::string&) {
  circuit_.watts = NumberWithin(words, 0, 1.0, 1e6, "The power");
}

void Shell::DoAntenna(const Words& words, const std::string& rest) {
  constexpr const char* kEnds[] = {"tx", "rx"};
  AntennaChoice& antenna = Choose(words, 0, kEnds, "The station") == 0
                               ? circuit_.tx_antenna
                               : circuit_.rx_antenna;
  AntennaChoice choice = antenna;
  choice.kind =
      static_cast<AntennaKind>(Choose(words, 1, kAntennaWords, "The antenna"));
  if (choice.kind == AntennaKind::kFile) {
    // The path can have spaces, so take the rest of the line.
    size_t at = rest.find_first_of(" \t");
    at = rest.find_first_not_of(" \t", at);
    at = rest.find_first_of(" \t", at);
    if (at == std::string::npos) {
      throw Mistake("Write the path of a VOACAP type 13 file after \"file\".");
    }
    choice.file = rest.substr(rest.find_first_not_of(" \t", at));
    if (gui::MakeGainTable(choice, 14.0) == nullptr) {
      throw Mistake("Can't read this type 13 file: " + choice.file);
    }
  } else if (words.size() > 2) {
    choice.height = NumberWithin(words, 2, 1.0, 200.0, "The height in metres");
  }
  antenna = choice;
}

void Shell::DoGround(const Words& words, const std::string&) {
  constexpr const char* kEnds[] = {"tx", "rx"};
  const bool tx = Choose(words, 0, kEnds, "The station") == 0;
  const auto kind =
      static_cast<GroundKind>(Choose(words, 1, kGroundWords, "The ground"));
  if (kind == GroundKind::kMap && ground_maps_.map() == nullptr) {
    throw Mistake(
        "ITU's map isn't on this computer. Write groundmap to read how to get "
        "it.");
  }
  (tx ? tx_ground_ : rx_ground_) = kind;
}

void Shell::DoHeading(const Words& words, const std::string&) {
  if (!words.empty() && Lower(words[0]) == "receiver") {
    circuit_.tx_turns = true;
    return;
  }
  circuit_.tx_heading = NumberWithin(
      words, 0, 0.0, 360.0, "The heading must be \"receiver\", or degrees. It");
  circuit_.tx_turns = false;
}

void Shell::DoNoise(const Words&, const std::string& rest) {
  std::string names;
  for (const gui::Noise& noise : gui::kNoises) {
    if (Lower(noise.name) == Lower(rest)) {
      circuit_.noise = noise.value;
      return;
    }
    names += (names.empty() ? "" : ", ") + Lower(noise.name);
  }
  throw Mistake("The noise can be " + names + ".");
}

void Shell::DoMode(const Words& words, const std::string&) {
  const int mode = Choose(words, 0, kModeWords, "The mode");
  circuit_.bandwidth = gui::kSignalModes[mode].bandwidth;
  circuit_.snr_needed = gui::kSignalModes[mode].snr;
}

void Shell::DoBandwidth(const Words& words, const std::string&) {
  circuit_.bandwidth = NumberWithin(words, 0, 1.0, 1e5, "The bandwidth in Hz");
}

void Shell::DoSnr(const Words& words, const std::string&) {
  circuit_.snr_needed = NumberWithin(words, 0, -30.0, 100.0, "The SNR in dB");
}

void Shell::DoPath(const Words& words, const std::string&) {
  constexpr const char* kWays[] = {"short", "long"};
  circuit_.long_path = Choose(words, 0, kWays, "The path") == 1;
}

void Shell::DoBands(const Words& words, const std::string&) {
  if (words.empty()) throw Mistake("Write one or more bands: bands 40 20 15");
  std::vector<double> bands;
  for (std::string word : words) {
    while (!word.empty() && word.back() == ',') word.pop_back();
    if (word.empty()) continue;
    const auto mhz = ParseBand(word);
    if (!mhz) throw Mistake(BandHelp(word));
    bands.push_back(*mhz);
  }
  std::sort(bands.begin(), bands.end());
  bands.erase(std::unique(bands.begin(), bands.end()), bands.end());
  if (bands.empty() || bands.size() > 30) {
    throw Mistake("Choose from 1 to 30 bands.");
  }
  bands_ = bands;
}

void Shell::SetShown(int shown) {
  time_ = shown;
  if (local_) time_ -= gui::LocalOffset(shown - gui::LocalOffset(shown));
  time_set_ = true;
}

void Shell::DoDate(const Words& words, const std::string&) {
  Date date = {};
  char more = 0;
  if (words.size() != 1 ||
      std::sscanf(words[0].c_str(), "%d-%d-%d%c", &date.year, &date.month,
                  &date.day, &more) != 3 ||
      date.year < 1900 || date.year > 2100 || date.month < 1 ||
      date.month > 12 || date.day < 1 ||
      date.day > gui::DaysInMonth(date.year, date.month - 1)) {
    throw Mistake("Write the date as 2027-01-15, from 1900 to 2100.");
  }
  --date.month;
  SetShown(gui::ToDays(date) * kDayMinutes + gui::MinuteOf(ToShown(time_)));
}

void Shell::DoTime(const Words& words, const std::string&) {
  const auto minute =
      words.size() == 1 ? gui::ParseTime(words[0]) : std::optional<int>();
  if (!minute) throw Mistake("Write the time as 18:30.");
  SetShown(gui::DayOf(ToShown(time_)) * kDayMinutes + *minute);
}

void Shell::DoNow(const Words&, const std::string&) {
  time_ = gui::CurrentTime();
  time_set_ = false;
}

void Shell::DoClock(const Words& words, const std::string&) {
  constexpr const char* kZones[] = {"utc", "local"};
  local_ = Choose(words, 0, kZones, "The clock") == 1;
}

void Shell::DoSunspots(const Words& words, const std::string&) {
  if (!words.empty() && Lower(words[0]) == "noaa") {
    own_spots_.reset();
    return;
  }
  own_spots_ = static_cast<int>(std::lround(NumberWithin(
      words, 0, 1.0, 311.0, "Sunspots must be \"noaa\", or your number. It")));
}

void Shell::DoColor(const Words& words, const std::string&) {
  constexpr const char* kStates[] = {"off", "on"};
  terminal_->set_colors(Choose(words, 0, kStates, "Colours") == 1);
}

// ---- Calculations
// ------------------------------------------------------------

void Shell::WaitForNoaa() {
  if (!space_weather_.running()) return;
  std::fprintf(stderr, "Downloading NOAA's data...\n");
  while (space_weather_.running()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  const std::string error = space_weather_.error();
  if (!error.empty()) std::fprintf(stderr, "%s\n", error.c_str());
}

Circuit Shell::Prepare() {
  if (!time_set_) time_ = gui::CurrentTime();
  const Date date = gui::ToDate(gui::DayOf(time_));
  circuit_.year = date.year;
  circuit_.month = date.month;
  if (own_spots_) {
    circuit_.ssn = *own_spots_;
  } else {
    space_weather_.DownloadIfOld();
    WaitForNoaa();
    const auto data = space_weather_.data();
    const auto month = data->months.find(date.year * 12 + date.month);
    if (month == data->months.end()) {
      throw Mistake(
          Format("NOAA has no sunspot number for %s %d. Write your "
                 "own, for example: sunspots 49",
                 gui::MonthName(date.month), date.year));
    }
    circuit_.ssn = month->second.R12();
  }
  for (const bool tx : {true, false}) {
    AntennaChoice& antenna = tx ? circuit_.tx_antenna : circuit_.rx_antenna;
    const GroundKind kind = tx ? tx_ground_ : rx_ground_;
    antenna.ground =
        gui::NeedsGround(antenna.kind) ? gui::GetGround(kind) : gui::Ground();
    const auto map = ground_maps_.map();
    if (gui::NeedsGround(antenna.kind) && kind == GroundKind::kMap &&
        map != nullptr) {
      const auto conductivity = map->Find(tx ? circuit_.tx : circuit_.rx);
      antenna.ground = conductivity ? gui::MakeGround(*conductivity)
                                    : gui::GetGround(GroundKind::kSea);
    }
  }
  return circuit_;
}

void Shell::CheckEngine() const {
  if (const std::string error = engine_.error(); !error.empty()) {
    throw Mistake(error);
  }
}

std::vector<Day> Shell::Predict(const Circuit& circuit,
                                const std::vector<double>& bands) {
  engine_.StartPath(circuit, bands);
  while (engine_.path_task().running()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  CheckEngine();
  const auto result = engine_.path_result();
  if (result == nullptr) throw Mistake("The calculation failed.");
  if (!result->bands[0][0].valid) {
    throw Mistake(
        "There is no prediction. The stations must be at least 10 km apart.");
  }
  return result->bands;
}

double Shell::Frequency(const Words& words, size_t index) const {
  if (index >= words.size()) return bands_[bands_.size() / 2];
  const auto mhz = ParseBand(words[index]);
  if (!mhz) throw Mistake(BandHelp(words[index]));
  return *mhz;
}

Metric Shell::ParseMetric(const Words& words, size_t index) const {
  if (index >= words.size()) return Metric::kReliability;
  return static_cast<Metric>(Choose(words, index, kMetricWords, "The value"));
}

int Shell::ColumnHour(int column) const {
  const int hours = gui::DayOf(Offset() * kHours);  // Rounded down
  return ((column - hours) % kHours + kHours) % kHours;
}

std::string Shell::HourName(int hour) const {
  return gui::FormatMinute(gui::MinuteOf(hour * 60 + Offset()));
}

// ---- Results
// -----------------------------------------------------------------

void Shell::PrintTitle(const Circuit& circuit, const std::string& what) const {
  const int shown = ToShown(time_);
  Print(terminal_->Bold(what) + "\n");
  Print(
      terminal_->Dim(Format(
          "%s to %s, %.0f km, %g W, %s, R12 %d", tx_text_.c_str(),
          rx_text_.c_str(),
          circuit.long_path ? 40030.0 - gui::DistanceKm(circuit.tx, circuit.rx)
                            : gui::DistanceKm(circuit.tx, circuit.rx),
          circuit.watts, gui::FormatDate(gui::DayOf(shown)).c_str(),
          circuit.ssn)) +
      "\n");
}

void Shell::DoShow(const Words&, const std::string&) {
  if (!time_set_) time_ = gui::CurrentTime();
  const auto row = [this](const char* name, const std::string& value) {
    Print(terminal_->Dim(Pad(name, 13)) + value + "\n");
  };
  row("Transmitter", tx_text_ + "  (" + gui::FormatPlace(circuit_.tx) + ")");
  row("  Power", Format("%g W", circuit_.watts));
  row("  Antenna", AntennaText(circuit_.tx_antenna, tx_ground_));
  if (gui::IsDirectional(circuit_.tx_antenna.kind)) {
    row("  Points to", circuit_.tx_turns ? "the receiver"
                                         : Format("%g°", circuit_.tx_heading));
  }
  row("Receiver", rx_text_ + "  (" + gui::FormatPlace(circuit_.rx) + ")");
  row("  Antenna", AntennaText(circuit_.rx_antenna, rx_ground_));
  for (const gui::Noise& noise : gui::kNoises) {
    if (noise.value == circuit_.noise) row("  Noise", noise.name);
  }
  std::string mode = "own values";
  for (const gui::SignalMode& item : gui::kSignalModes) {
    if (item.bandwidth == circuit_.bandwidth &&
        item.snr == circuit_.snr_needed) {
      mode = item.name;
    }
  }
  row("  Listens to", mode + Format(", needs %g dB in %g Hz",
                                    circuit_.snr_needed, circuit_.bandwidth));
  row("Path", Format("%s, %.0f° from the transmitter, %.0f km",
                     circuit_.long_path ? "long" : "short",
                     std::fmod(gui::BearingDegrees(circuit_.tx, circuit_.rx) +
                                   (circuit_.long_path ? 180.0 : 0.0),
                               360.0),
                     circuit_.long_path
                         ? 40030.0 - gui::DistanceKm(circuit_.tx, circuit_.rx)
                         : gui::DistanceKm(circuit_.tx, circuit_.rx)));
  std::string bands;
  for (const double mhz : bands_) {
    bands += (bands.empty() ? "" : ", ") + gui::BandName(mhz);
  }
  row("Bands", bands);
  const int shown = ToShown(time_);
  row("Time", gui::FormatDate(gui::DayOf(shown)) + "  " +
                  gui::FormatMinute(gui::MinuteOf(shown)) + " " + ZoneName() +
                  (local_ ? " (" + gui::FormatOffset(Offset()) + ")" : "") +
                  (time_set_ ? "" : ", follows the clock"));
  if (own_spots_) {
    row("Sunspots", Format("%d, your own number", *own_spots_));
    return;
  }
  const auto data = space_weather_.data();
  const Date date = gui::ToDate(gui::DayOf(time_));
  const auto month = data->months.find(date.year * 12 + date.month);
  row("Sunspots",
      month == data->months.end()
          ? std::string("from NOAA")
          : Format("from NOAA: %.1f %s, R12 %d for P.533", month->second.number,
                   month->second.predicted ? "predicted" : "observed",
                   month->second.R12()));
  if (const auto day = data->days.find(gui::DayOf(time_));
      day != data->days.end()) {
    std::string text;
    if (day->second.flux) text += Format("solar flux %.0f", *day->second.flux);
    if (day->second.a) text += Format(", A %d", *day->second.a);
    if (day->second.kp) text += Format(", Kp %.0f", *day->second.kp);
    if (day->second.forecast) text += " (forecast)";
    row("", text);
  }
}

void Shell::DoHour(const Words&, const std::string&) {
  const Circuit circuit = Prepare();
  const std::vector<Day> days = Predict(circuit, bands_);
  PrintTitle(circuit, "All bands at " +
                          gui::FormatMinute(gui::MinuteOf(ToShown(time_))) +
                          " " + ZoneName());
  Print(Pad("Band", 11) + Pad("Reliability", 13) + Pad("SNR", 8) +
        Pad("Field", 17) + Pad("Signal", 10) + "Open modes\n");
  const int minute = gui::MinuteOf(time_);
  for (size_t i = 0; i < bands_.size(); ++i) {
    const Prediction p = gui::AtMinute(days[i], minute);
    const int level = gui::MetricLevel(Metric::kReliability, p.reliability);
    const std::string share = Pad(Format("%.0f%%", p.reliability), 5, true);
    Print(Pad(gui::BandName(bands_[i]), 11) +
          (level < 0
               ? share
               : terminal_->On(LevelRgb(Metric::kReliability, level), share)) +
          std::string(8, ' ') + Pad(Format("%.0f dB", p.snr), 8) +
          Pad(gui::FormatField(p.field), 17) +
          Pad(gui::FormatSUnits(p.power), 10) + gui::OpenModes(p, circuit) +
          "\n");
  }
  const Prediction p = gui::AtMinute(days[0], minute);
  Print(
      Format("MUF: %.1f MHz on half of the days, %.1f on 90%%, %.1f on 10%%\n",
             p.muf, p.muf_low, p.muf_high));
}

void Shell::DoTable(const Words& words, const std::string&) {
  const Metric metric = ParseMetric(words, 0);
  const Circuit circuit = Prepare();
  const std::vector<Day> days = Predict(circuit, bands_);
  PrintTitle(circuit,
             std::string(gui::MetricName(metric)) + " by hour, " + ZoneName());
  // Two halves in a narrow window
  const int per_row = terminal_->Columns() >= 107 ? 24 : 12;
  const int now = gui::MinuteOf(time_ + 30) / 60;
  for (int first = 0; first < kHours; first += per_row) {
    std::string line = Pad("", 11);
    for (int column = first; column < first + per_row; ++column) {
      const int hour = ColumnHour(column);
      const std::string name = Pad(HourName(hour).substr(0, 2), 4, true);
      line += hour == now ? terminal_->Bold(name) : terminal_->Dim(name);
    }
    Print(line + "\n");
    for (size_t i = 0; i < bands_.size(); ++i) {
      line = Pad(gui::BandName(bands_[i]), 11);
      for (int column = first; column < first + per_row; ++column) {
        const Prediction& p = days[i][ColumnHour(column)];
        const int level =
            gui::MetricLevel(metric, gui::MetricValue(metric, p, circuit));
        const std::string cell =
            Pad(level < 0 ? "." : gui::ShortValue(metric, p, circuit), 4, true);
        line += level < 0 ? cell : terminal_->On(LevelRgb(metric, level), cell);
      }
      Print(line + "\n");
    }
    line = Pad("MUF 50%", 11);
    for (int column = first; column < first + per_row; ++column) {
      line += Pad(Format("%.0f", days[0][ColumnHour(column)].muf), 4, true);
    }
    Print(line + "\n");
  }
  if (terminal_->colors()) Print(Legend(*terminal_, metric) + "\n");
}

void Shell::DoDay(const Words& words, const std::string&) {
  const double mhz = Frequency(words, 0);
  const Circuit circuit = Prepare();
  const Day day = Predict(circuit, {mhz})[0];
  PrintTitle(circuit, gui::BandName(mhz) + Format(" (%g MHz) by hour, ", mhz) +
                          ZoneName());
  Print("Hour    SNR   Reliability            MUF    Open modes\n");
  const int now = gui::MinuteOf(time_ + 30) / 60;
  for (int column = 0; column < kHours; ++column) {
    const int hour = ColumnHour(column);
    const Prediction& p = day[hour];
    const int level = gui::MetricLevel(Metric::kReliability, p.reliability);
    const int length = static_cast<int>(std::lround(p.reliability / 10.0));
    const std::string bar =
        length == 0 || level < 0
            ? std::string(length, '#')
            : terminal_->On(
                  LevelRgb(Metric::kReliability, level),
                  std::string(length, terminal_->colors() ? ' ' : '#'));
    const std::string name = Pad(HourName(hour), 6);
    Print((hour == now ? terminal_->Bold(name) : name) +
          Pad(Format("%.0f dB", p.snr), 7, true) + "  " +
          Pad(Format("%.0f%%", p.reliability), 5, true) + " " + bar +
          std::string(12 - length, ' ') + Pad(Format("%.1f", p.muf), 8, true) +
          "    " + gui::OpenModes(p, circuit) + "\n");
  }
}

void Shell::DoHops(const Words& words, const std::string&) {
  const double mhz = Frequency(words, 0);
  const Circuit circuit = Prepare();
  const int hour = gui::MinuteOf(time_ + 30) / 60;
  const gui::Details details = engine_.GetDetails(circuit, mhz, hour);
  CheckEngine();
  if (!details.prediction.valid) {
    throw Mistake(
        "There is no prediction. The stations must be at least 10 km apart.");
  }
  PrintTitle(circuit,
             gui::BandName(mhz) + " at " + HourName(hour) + " " + ZoneName());
  Print(Format("Direction    %.0f° out, %.0f° back\n", details.tx_bearing,
               details.rx_bearing));
  Print(Format("Elevation    %.0f°\n", details.elevation));
  Print(Format("Noise        %.0f dB, mostly %s\n", details.noise,
               details.noise_source.c_str()));
  if (details.modes.empty()) {
    Print(details.distance > 7000.0
              ? "P.533 doesn't use separate hops on paths over 7,000 km.\n"
              : "P.533 finds no hops.\n");
    return;
  }
  Print("\n  Hops  MUF        Angle  Height   Field\n");
  for (const gui::ModeResult& mode : details.modes) {
    Print(std::string(mode.dominant ? "* " : "  ") + Pad(mode.name, 6) +
          Pad(Format("%.1f MHz", mode.muf), 11) +
          Pad(Format("%.0f°", mode.elevation), 7) +
          Pad(Format("%.0f km", mode.height), 9) +
          gui::FormatField(static_cast<float>(mode.field)) + "\n");
  }
  Print("* is the strongest one.\n");
}

void Shell::DoMap(const Words& words, const std::string&) {
  // The band and the value can stand alone.
  const bool has_band = !words.empty() && ParseBand(words[0]).has_value();
  const double mhz = has_band ? Frequency(words, 0) : Frequency({}, 0);
  const Metric metric = ParseMetric(words, has_band ? 1 : 0);
  const Circuit circuit = Prepare();
  const int hour = gui::MinuteOf(time_ + 30) / 60;
  engine_.StartMap(circuit, mhz, hour);
  while (engine_.map_task().running()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  CheckEngine();
  const auto map = engine_.map_result();
  if (map == nullptr) throw Mistake("The calculation failed.");
  PrintTitle(circuit, std::string(gui::MetricName(metric)) + " on " +
                          gui::BandName(mhz) + " at " + HourName(hour) + " " +
                          ZoneName());
  Print(WorldMap(*terminal_, *map, circuit, metric,
                 gui::DayOf(time_ + 30) + hour / 24.0));
  Print(Legend(*terminal_, metric) + "\n");
  Print("T transmitter, R receiver, S Sun, M Moon\n");
}

void Shell::DoExport(const Words& words, const std::string& rest) {
  if (words.empty()) throw Mistake("Write the name of the file.");
  const Circuit circuit = Prepare();
  const std::vector<Day> days = Predict(circuit, bands_);
  std::ofstream file(rest);
  file << "mhz,hour_utc,snr_db,reliability_percent,field_dbuv_m,power_dbm,"
          "muf_mhz\n";
  for (size_t i = 0; i < bands_.size(); ++i) {
    for (int hour = 0; hour < kHours; ++hour) {
      const Prediction& p = days[i][hour];
      file << Format("%g,%d,%.1f,%.1f,%.1f,%.1f,%.1f\n", bands_[i], hour, p.snr,
                     p.reliability, p.field, p.power, p.muf);
    }
  }
  file.close();
  if (!file) throw Mistake("Can't write " + rest);
  Print(Format("%d rows are in ", static_cast<int>(bands_.size()) * kHours) +
        rest + "\n");
}

// ---- Others
// ------------------------------------------------------------------

void Shell::DoUpdate(const Words&, const std::string&) {
  space_weather_.Download();
  WaitForNoaa();
  if (!space_weather_.error().empty()) {
    throw Mistake("The last data is still in use, if there is any.");
  }
  Print("NOAA's data is up to date.\n");
}

void Shell::DoGroundMap(const Words& words, const std::string& rest) {
  const std::string action = words.empty() ? "" : Lower(words[0]);
  if (action == "import" && words.size() > 1) {
    ground_maps_.Import(rest.substr(rest.find_first_not_of(" \t", 6)));
  } else if (action == "download" && words.size() > 1 &&
             Lower(words[1]) == "accept") {
    std::fprintf(stderr, "Downloading ITU's map (8 MB)...\n");
    ground_maps_.Download();
  } else {
    Print(
        "ITU's World Atlas of Ground Conductivities (Rec. ITU-R P.832) gives "
        "the ground at\neach station. The map belongs to ITU, so this program "
        "doesn't contain it. The licence\nis CC BY-NC-ND 3.0 IGO: name ITU as "
        "the source, don't use the map commercially, and\ndon't share changed "
        "versions.\n  https://creativecommons.org/licenses/by-nc-nd/3.0/igo/\n"
        "\nTo accept the licence and download it: groundmap download accept\n"
        "To use a file from ITU's page:         groundmap import FILE\n"
        "Then:                                  ground tx map\n");
    Print(ground_maps_.map() != nullptr ? "The map is on this computer.\n"
                                        : "The map isn't on this computer.\n");
    return;
  }
  while (ground_maps_.running()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  bool failed = false;
  const std::string message = ground_maps_.message(&failed);
  if (failed) throw Mistake(message);
  Print(message + "\n");
}

void Shell::DoHelp(const Words& words, const std::string&) {
  for (const Command& command : Commands()) {
    if (!words.empty() && Lower(words[0]) != command.name) continue;
    if (words.empty() && std::string(command.name) == "show") {
      Print(terminal_->Bold("Results") + "\n");
    } else if (words.empty() && std::string(command.name) == "setup") {
      Print(terminal_->Bold("Settings") + "\n");
    } else if (words.empty() && std::string(command.name) == "update") {
      Print(terminal_->Bold("Others") + "\n");
    }
    Print("  " + Pad(std::string(command.name) + " " + command.usage, 33) +
          command.help + "\n");
  }
  if (words.empty()) {
    Print(
        "VALUE is reliability, snr, field, s or modes. The start of a command "
        "is enough.\n");
  }
}

void Shell::Setup() {
  Print("Press Enter to keep the value in brackets.\n");
  bool open = true;
  const auto ask = [&](const std::string& question, const std::string& old,
                       const std::string& command) {
    while (open) {
      Print(question + " [" + old + "]: ");
      std::fflush(stdout);
      std::string answer;
      if (!std::getline(std::cin, answer)) {
        open = false;
        finished_ = true;
        Print("\n");
        return;
      }
      if (Split(answer).empty() || Run(command + " " + answer)) return;
    }
  };
  ask("Your location, a locator or coordinates", tx_text_, "tx");
  ask("The other station", rx_text_, "rx");
  ask("Power in watts", Format("%g", circuit_.watts), "power");
  ask("Antenna: dipole, yagi, vertical or isotropic",
      kAntennaWords[static_cast<int>(circuit_.tx_antenna.kind)], "antenna tx");
  if (circuit_.tx_antenna.kind == AntennaKind::kDipole ||
      circuit_.tx_antenna.kind == AntennaKind::kYagi) {
    ask("Its height in metres", Format("%g", circuit_.tx_antenna.height),
        std::string("antenna tx ") +
            kAntennaWords[static_cast<int>(circuit_.tx_antenna.kind)]);
  }
  ask("Mode: ssb, cw, rtty, ft8 or am", "no change", "mode");
  std::string bands;
  for (const double mhz : bands_)
    bands += (bands.empty() ? "" : " ") + BandWord(mhz);
  ask("Bands, like 40 20 bc31 14.074", bands, "bands");
  if (open) Print("Ready. Try: hour, table, map 20\n");
}

bool Shell::Load(const std::string& path) {
  std::ifstream file(path);
  if (!file) return false;
  bool good = true;
  for (std::string line; std::getline(file, line);) good &= Run(line);
  return good;
}

bool Shell::Save(const std::string& path) const {
  std::ofstream file(path);
  file << "# The settings of heliohop-shell. Each line is a command.\n"
       << "tx " << tx_text_ << "\nrx " << rx_text_ << "\n"
       << Format("power %.10g\n", circuit_.watts);
  const auto antenna = [&](const char* name, const AntennaChoice& choice,
                           GroundKind ground) {
    file << "antenna " << name << " "
         << kAntennaWords[static_cast<int>(choice.kind)] << " "
         << (choice.kind == AntennaKind::kFile ? choice.file
                                               : Format("%g", choice.height))
         << "\nground " << name << " " << kGroundWords[static_cast<int>(ground)]
         << "\n";
  };
  antenna("tx", circuit_.tx_antenna, tx_ground_);
  antenna("rx", circuit_.rx_antenna, rx_ground_);
  file << "heading "
       << (circuit_.tx_turns ? "receiver" : Format("%g", circuit_.tx_heading))
       << "\n";
  for (const gui::Noise& noise : gui::kNoises) {
    if (noise.value == circuit_.noise) file << "noise " << noise.name << "\n";
  }
  file << Format("bandwidth %.10g\nsnr %.10g\n", circuit_.bandwidth,
                 circuit_.snr_needed)
       << "path " << (circuit_.long_path ? "long" : "short") << "\nbands";
  for (const double mhz : bands_) file << " " << BandWord(mhz);
  file << "\n";
  if (time_set_) {  // In UTC, before the clock changes
    const Date date = gui::ToDate(gui::DayOf(time_));
    file << "clock utc\n"
         << Format("date %04d-%02d-%02d\n", date.year, date.month + 1, date.day)
         << "time " << gui::FormatMinute(gui::MinuteOf(time_)) << "\n";
  }
  file << "clock " << (local_ ? "local" : "utc") << "\nsunspots "
       << (own_spots_ ? std::to_string(*own_spots_) : "noaa") << "\n";
  file.close();
  return !file.fail();
}

}  // namespace shell
