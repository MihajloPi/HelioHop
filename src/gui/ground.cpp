#include "ground.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <utility>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace gui {
namespace {

namespace fs = std::filesystem;

constexpr Ground kGrounds[] = {
    {1.0, 5.0}, {5.0, 13.0}, {30.0, 20.0}, {5000.0, 81.0}};
constexpr double kUnknown = 3.0;  // mS/m, where the atlas gives 0
constexpr std::uintmax_t kLargestFile = 100u << 20;

constexpr const char* kUrl =
    "https://br-geoportal.itu.int/ITU-R/BR-Geo/wfs?service=WFS&version=2.0.0"
    "&request=GetFeature&typeNames=vector%3Agc_mf"
    "&outputFormat=application%2Fjson";

// The program curl is part of Windows and macOS, and common on Linux.
// Returns its exit code, -1 if it can't start or -2 if it was cancelled.
int RunCurl(const std::string& path, const std::atomic<bool>& cancelled) {
#if defined(_WIN32)
  wchar_t folder[MAX_PATH];
  if (GetSystemDirectoryW(folder, MAX_PATH) == 0) return -1;
  const std::wstring program = std::wstring(folder) + L"\\curl.exe";
  const std::string url = kUrl;
  std::wstring command = L"\"" + program +
                         L"\" -f -s -L --proto =https --max-time 600 -o \"" +
                         fs::path(path).wstring() + L"\" \"" +
                         std::wstring(url.begin(), url.end()) + L"\"";
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE,
                      CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
    return -1;
  }
  DWORD code = 0;
  bool stopped = false;
  while (WaitForSingleObject(process.hProcess, 100) == WAIT_TIMEOUT) {
    if (cancelled && !stopped) {
      TerminateProcess(process.hProcess, 1);
      stopped = true;
    }
  }
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return stopped ? -2 : static_cast<int>(code);
#else
  const char* arguments[] = {"curl",    "-f",         "-s",         "-L",
                             "--proto", "=https",     "--max-time", "600",
                             "-o",      path.c_str(), kUrl,         nullptr};
  pid_t process = 0;
  if (posix_spawnp(&process, "curl", nullptr, nullptr,
                   const_cast<char* const*>(arguments), environ) != 0) {
    return -1;
  }
  int status = 0;
  bool stopped = false;
  while (waitpid(process, &status, WNOHANG) == 0) {
    if (cancelled && !stopped) {
      kill(process, SIGTERM);
      stopped = true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  if (stopped) return -2;
  // A shell reports a missing program as 127.
  if (!WIFEXITED(status) || WEXITSTATUS(status) == 127) return -1;
  return WEXITSTATUS(status);
#endif
}

}  // namespace

// Reads the parts of a GeoJSON file that the map needs.
class GroundMapReader {
 public:
  explicit GroundMapReader(const std::string& text)
      : at_(text.c_str()), end_(at_ + text.size()) {}

  // Returns false if the text is not a map of conductivities.
  bool Read(GroundMap* map) {
    bool found = false;
    return ReadObject([&](const std::string& key) {
             if (key != "features") return Skip(0);
             found = true;
             return ReadArray([&] { return ReadFeature(map); });
           }) &&
           found && !map->areas_.empty();
  }

 private:
  static constexpr int kDeepest = 64;

  void SkipSpace() {
    while (at_ < end_ && std::strchr(" \t\r\n", *at_) != nullptr) ++at_;
  }
  char Peek() {
    SkipSpace();
    return at_ < end_ ? *at_ : '\0';
  }
  bool Take(char c) {
    if (Peek() != c) return false;
    ++at_;
    return true;
  }

  bool ReadString(std::string* text) {
    if (!Take('"')) return false;
    while (at_ < end_ && *at_ != '"') {
      // The names that matter have no escaped characters.
      if (*at_ == '\\' && ++at_ == end_) return false;
      text->push_back(*at_++);
    }
    return Take('"');
  }

  bool ReadNumber(double* value) {
    SkipSpace();
    char* after = nullptr;
    *value = std::strtod(at_, &after);
    if (after == at_ || after > end_ || !std::isfinite(*value)) return false;
    at_ = after;
    return true;
  }

  template <typename Item>
  bool ReadArray(const Item& item) {
    if (!Take('[')) return false;
    if (Take(']')) return true;
    do {
      if (!item()) return false;
    } while (Take(','));
    return Take(']');
  }

  template <typename Member>
  bool ReadObject(const Member& member) {
    if (!Take('{')) return false;
    if (Take('}')) return true;
    do {
      std::string key;
      if (!ReadString(&key) || !Take(':') || !member(key)) return false;
    } while (Take(','));
    return Take('}');
  }

  bool Skip(int depth) {
    if (depth > kDeepest) return false;
    const char c = Peek();
    if (c == '{') {
      return ReadObject([&](const std::string&) { return Skip(depth + 1); });
    }
    if (c == '[') return ReadArray([&] { return Skip(depth + 1); });
    if (c == '"') {
      std::string text;
      return ReadString(&text);
    }
    const char* start = at_;
    while (at_ < end_ && std::strchr(",]} \t\r\n", *at_) == nullptr) ++at_;
    return at_ > start;
  }

  bool ReadFeature(GroundMap* map) {
    GroundMap::Area area;
    bool has_value = false;
    const bool good = ReadObject([&](const std::string& key) {
      if (key == "properties") {
        return ReadObject([&](const std::string& name) {
          if (name != "gnd_cond") return Skip(0);
          has_value = true;
          return ReadNumber(&area.conductivity);
        });
      }
      if (key == "geometry") {
        return ReadObject([&](const std::string& name) {
          return name == "coordinates" ? ReadRings(&area, 0) : Skip(0);
        });
      }
      return Skip(0);
    });
    if (!good || !has_value || area.conductivity < 0.0) return false;
    if (area.conductivity == 0.0) area.conductivity = kUnknown;
    map->areas_.push_back(std::move(area));
    return true;
  }

  // Reads the rings of a polygon, or of an array of polygons.
  bool ReadRings(GroundMap::Area* area, int depth) {
    if (depth > 3) return false;
    // A ring starts with a point: two brackets, then a number.
    const char* start = at_;
    const bool ring = Take('[') && Take('[') && Peek() != '[' && Peek() != ']';
    at_ = start;
    if (!ring) return ReadArray([&] { return ReadRings(area, depth + 1); });

    GroundMap::Ring result;
    const bool good = ReadArray([&] {
      double point[2] = {};
      int count = 0;
      const bool read = ReadArray([&] {
        double value = 0.0;
        if (!ReadNumber(&value)) return false;
        if (count < 2) point[count] = value;
        ++count;
        return true;
      });
      if (!read || count < 2 || std::fabs(point[0]) > 360.0 ||
          std::fabs(point[1]) > 90.1) {
        return false;
      }
      result.south = std::min(result.south, point[1]);
      result.north = std::max(result.north, point[1]);
      result.east = std::max(result.east, point[0]);
      result.points.push_back(static_cast<float>(point[0]));
      result.points.push_back(static_cast<float>(point[1]));
      return true;
    });
    area->rings.push_back(std::move(result));
    return good;
  }

  const char* at_;
  const char* const end_;
};

const char* GroundName(GroundKind kind) {
  constexpr const char* kNames[kGroundKinds] = {
      "Poor, 1 mS/m", "Average, 5 mS/m", "Good, 30 mS/m", "Sea water",
      "ITU map"};
  return kNames[static_cast<int>(kind)];
}

Ground GetGround(GroundKind kind) {
  return kind == GroundKind::kMap ? Ground() : kGrounds[static_cast<int>(kind)];
}

Ground MakeGround(double conductivity) {
  const Ground* above = std::begin(kGrounds);
  while (above != std::end(kGrounds) && above->conductivity < conductivity) {
    ++above;
  }
  if (above == std::begin(kGrounds)) return {conductivity, above->permittivity};
  if (above == std::end(kGrounds)) {
    return {conductivity, (above - 1)->permittivity};
  }
  const Ground* below = above - 1;
  const double part = std::log(conductivity / below->conductivity) /
                      std::log(above->conductivity / below->conductivity);
  return {conductivity, below->permittivity +
                            part * (above->permittivity - below->permittivity)};
}

std::shared_ptr<const GroundMap> GroundMap::Parse(const std::string& text,
                                                  std::string* error) {
  auto map = std::make_shared<GroundMap>();
  if (!GroundMapReader(text).Read(map.get())) {
    *error = "This file isn't ITU's map of ground conductivities (GeoJSON).";
    return nullptr;
  }
  return map;
}

std::optional<double> GroundMap::FindExactly(const Place& place) const {
  std::optional<double> result;
  for (const Area& area : areas_) {
    // A place is inside if a line to the east crosses an odd number of edges.
    bool inside = false;
    for (const Ring& ring : area.rings) {
      if (place.lat < ring.south || place.lat > ring.north ||
          place.lng > ring.east) {
        continue;
      }
      const std::vector<float>& p = ring.points;
      for (std::size_t i = 0; i + 3 < p.size(); i += 2) {
        const double y1 = p[i + 1];
        const double y2 = p[i + 3];
        if ((y1 > place.lat) == (y2 > place.lat)) continue;
        const double x =
            p[i] + (p[i + 2] - p[i]) * (place.lat - y1) / (y2 - y1);
        if (x > place.lng) inside = !inside;
      }
    }
    if (inside) result = area.conductivity;
  }
  return result;
}

std::optional<double> GroundMap::Find(const Place& place) const {
  if (const auto value = FindExactly(place)) return value;
  for (const double km : {2.0, 4.0, 6.0, 8.0, 10.0, 15.0, 20.0, 30.0}) {
    for (int bearing = 0; bearing < 360; bearing += 30) {
      if (const auto value = FindExactly(Travel(place, bearing, km))) {
        return value;
      }
    }
  }
  return std::nullopt;
}

const char* GroundMapStore::Page() {
  return "https://br-geoportal.itu.int/ITU-R/BR-GeoCatalogue/BR-GeoApi/"
         "collections/idwm/items/gcmf";
}

GroundMapStore::GroundMapStore(std::string path, const std::string& other_path)
    : path_(std::move(path)) {
  std::string error;
  std::error_code code;
  if (!path_.empty() && fs::exists(path_, code)) {
    if (!Load(path_, &error)) SetMessage(error, true);
  } else if (!other_path.empty() && fs::exists(other_path, code)) {
    // Only read it: it isn't a file of this program.
    std::ifstream file(other_path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
    map_ = GroundMap::Parse(text, &error);
  }
}

GroundMapStore::~GroundMapStore() {
  cancelled_ = true;
  if (thread_.joinable()) thread_.join();
}

void GroundMapStore::Download() { Start(true, ""); }

void GroundMapStore::Import(const std::string& path) { Start(false, path); }

void GroundMapStore::Start(bool download, const std::string& path) {
  if (running_) return;
  if (thread_.joinable()) thread_.join();
  running_ = true;
  cancelled_ = false;
  SetMessage("", false);
  thread_ = std::thread([this, download, path] {
    std::string error;
    if (!download) {
      if (Load(path, &error)) {
        SetMessage("The map is ready.", false);
      } else {
        SetMessage(error, true);
      }
    } else if (path_.empty()) {
      SetMessage("There is no folder to keep the map in.", true);
    } else {
      const std::string part = path_ + ".part";
      const int code = RunCurl(part, cancelled_);
      if (code == -2) {
        SetMessage("The download was cancelled.", false);
      } else if (code == -1) {
        SetMessage(
            "The program curl is missing. Download the map from ITU's page "
            "and import it.",
            true);
      } else if (code != 0) {
        SetMessage("The download failed (curl error " + std::to_string(code) +
                       "). Try again later, or download the map from ITU's "
                       "page and import it.",
                   true);
      } else if (!Load(part, &error)) {
        SetMessage("ITU's answer isn't the map. Try again later.", true);
      } else {
        SetMessage("The map is ready.", false);
      }
      std::error_code ignored;
      fs::remove(part, ignored);
    }
    running_ = false;
  });
}

bool GroundMapStore::Load(const std::string& path, std::string* error) {
  std::error_code code;
  const std::uintmax_t size = fs::file_size(path, code);
  std::ifstream file(path, std::ios::binary);
  if (code || !file) {
    *error = "Can't open " + path;
    return false;
  }
  if (size > kLargestFile) {
    *error = "This file is too large to be ITU's map.";
    return false;
  }
  const std::string text((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());
  file.close();
  auto map = GroundMap::Parse(text, error);
  if (map == nullptr) return false;
  if (!path_.empty() && !fs::equivalent(path, path_, code)) {
    const std::string copy = path_ + ".new";
    std::ofstream out(copy, std::ios::binary);
    out << text;
    out.close();
    if (out) fs::rename(copy, path_, code);
    if (!out || code) {
      fs::remove(copy, code);
      *error = "Can't write " + path_;
      return false;
    }
  }
  std::lock_guard<std::mutex> lock(mutex_);
  map_ = std::move(map);
  return true;
}

void GroundMapStore::Remove() {
  if (running_) return;
  std::error_code code;
  if (!path_.empty()) fs::remove(path_, code);
  if (code) {
    SetMessage("Can't delete " + path_, true);
    return;
  }
  SetMessage("The map was removed.", false);
  std::lock_guard<std::mutex> lock(mutex_);
  map_ = nullptr;
}

double GroundMapStore::megabytes() const {
  std::error_code code;
  const std::uintmax_t size = fs::file_size(path_ + ".part", code);
  return code ? 0.0 : static_cast<double>(size) / 1e6;
}

std::shared_ptr<const GroundMap> GroundMapStore::map() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return map_;
}

std::string GroundMapStore::message(bool* failed) const {
  std::lock_guard<std::mutex> lock(mutex_);
  *failed = failed_;
  return message_;
}

void GroundMapStore::SetMessage(const std::string& message, bool failed) {
  std::lock_guard<std::mutex> lock(mutex_);
  message_ = message;
  failed_ = failed;
}

}  // namespace gui
