#include "files.h"

#include <cstdlib>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace gui {

namespace fs = std::filesystem;

namespace {

bool HasData(const fs::path& folder) {
  std::error_code error;
  return fs::exists(folder / "ionos01.bin", error);
}

// Copies the settings of the program from before it was called HelioHop.
void CopyOldSettings(const fs::path& from, const fs::path& to) {
  std::error_code error;
  for (const char* file : {"gui.ini", "ground_conductivity.json"}) {
    if (fs::exists(from / file, error)) {
      fs::copy_file(from / file, to / file, fs::copy_options::skip_existing,
                    error);
    }
  }
}

}  // namespace

fs::path ProgramFolder(const char* program) {
  std::error_code error;
#if defined(_WIN32)
  wchar_t path[32768];
  const DWORD length = GetModuleFileNameW(nullptr, path, 32768);
  if (length > 0 && length < 32768) return fs::path(path).parent_path();
#elif defined(__linux__)
  const fs::path path = fs::read_symlink("/proc/self/exe", error);
  if (!error) return path.parent_path();
#endif
  return fs::absolute(program, error).parent_path();
}

std::string FindData(fs::path folder) {
  std::vector<fs::path> places;
  for (int i = 0; i < 6 && !folder.empty(); ++i) {
    places.push_back(folder / "ITURHFProp" / "Data");
    places.push_back(folder / "Data");
    places.push_back(folder / "share" / "iturhfprop" / "data");
    folder = folder.parent_path();
  }
  places.emplace_back(HELIOHOP_INSTALLED_DATA);
  places.emplace_back(HELIOHOP_SOURCE_DATA);
  for (const fs::path& place : places) {
    if (HasData(place)) return place.generic_string() + "/";
  }
  return "";
}

std::string FindSettings(const fs::path& program_folder) {
  std::error_code error;
  if (fs::exists(program_folder / "portable.txt", error)) {
    return (program_folder / "settings.ini").string();
  }
#if defined(_WIN32)
  const char* base = std::getenv("APPDATA");
  const fs::path parent = base == nullptr ? "" : fs::path(base);
  const char* const names[] = {"HelioHop", "ITURHFProp"};
#else
  const char* config = std::getenv("XDG_CONFIG_HOME");
  const char* home = std::getenv("HOME");
  const fs::path parent = config != nullptr && *config != '\0'
                              ? fs::path(config)
                          : home != nullptr ? fs::path(home) / ".config"
                                            : "";
  const char* const names[] = {"heliohop", "iturhfprop"};
#endif
  if (parent.empty()) return "";
  const fs::path folder = parent / names[0];
  // Only the first time, so that deleting the settings starts again.
  const bool is_new = fs::create_directories(folder, error);
  if (error) return "";
  if (is_new) CopyOldSettings(parent / names[1], folder);
  return (folder / "gui.ini").string();
}

std::string FindGroundMap(const std::string& settings) {
  if (settings.empty()) return "";
  return (fs::path(settings).parent_path() / "ground_conductivity.json")
      .string();
}

std::string FindSpaceWeather(const std::string& settings) {
  if (settings.empty()) return "";
  return (fs::path(settings).parent_path() / "noaa").string();
}

}  // namespace gui
