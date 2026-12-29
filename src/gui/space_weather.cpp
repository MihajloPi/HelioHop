#include "space_weather.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>
#include <utility>

#include "download.h"
#include "sky.h"

namespace gui {
namespace {

namespace fs = std::filesystem;

constexpr int kOld = 6 * 60;  // Minutes
constexpr std::uintmax_t kLargestFile = 10u << 20;

// Calls use(object) for each object of a flat JSON array.
template <typename Use>
void ForEachObject(const std::string& text, Use use) {
  size_t start = 0;
  while ((start = text.find('{', start)) != std::string::npos) {
    const size_t end = text.find('}', start);
    if (end == std::string::npos) return;
    use(text.substr(start, end - start));
    start = end;
  }
}

// Returns the text after a key, without the quote of a string, or null.
const char* Find(const std::string& object, const char* key) {
  const size_t at = object.find('"' + std::string(key) + '"');
  if (at == std::string::npos) return nullptr;
  const char* value = object.c_str() + at + std::strlen(key) + 2;
  while (*value != '\0' && std::strchr(" :\"", *value) != nullptr) ++value;
  return value;
}

std::optional<double> Number(const std::string& object, const char* key) {
  const char* value = Find(object, key);
  if (value == nullptr) return {};
  char* end = nullptr;
  const double number = std::strtod(value, &end);
  if (end == value || !(number >= 0.0 && number < 1e4)) return {};
  return number;
}

bool IsDate(int year, int month, int day) {
  return year >= 1700 && year <= 2200 && month >= 0 && month < 12 && day >= 1 &&
         day <= 31;
}

void ReadMonths(const std::string& text, const char* key, bool predicted,
                SpaceWeather* data) {
  ForEachObject(text, [&](const std::string& object) {
    const char* tag = Find(object, "time-tag");
    const auto number = Number(object, key);  // -1 if NOAA has no value yet
    int year = 0;
    int month = 0;
    if (tag == nullptr || !number ||
        std::sscanf(tag, "%d-%d", &year, &month) != 2 ||
        !IsDate(year, month - 1, 1)) {
      return;
    }
    data->months.insert(
        {year * 12 + month - 1, SpaceWeather::Spots{*number, predicted}});
  });
}

void ReadObserved(const std::string& text, SpaceWeather* data) {
  ReadMonths(text, "smoothed_ssn", false, data);
}

void ReadPredicted(const std::string& text, SpaceWeather* data) {
  ReadMonths(text, "predicted_ssn", true, data);
}

void ReadKp(const std::string& text, SpaceWeather* data) {
  ForEachObject(text, [&](const std::string& object) {
    const char* tag = Find(object, "time_tag");
    const char* kind = Find(object, "observed");
    const auto kp = Number(object, "kp");
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    if (tag == nullptr || kind == nullptr || !kp ||
        std::sscanf(tag, "%d-%d-%dT%d", &year, &month, &day, &hour) != 4 ||
        !IsDate(year, month - 1, day)) {
      return;
    }
    data->kp[(ToDays({year, month - 1, day}) * 24 + hour) * 60] = {
        *kp, std::strncmp(kind, "observed", 8) != 0};
  });
}

// Lines like "2026 12 28  105     72 ..."
void ReadPastDays(const std::string& text, SpaceWeather* data) {
  std::istringstream lines(text);
  for (std::string line; std::getline(lines, line);) {
    int year = 0;
    int month = 0;
    int day = 0;
    double flux = 0.0;
    if (std::sscanf(line.c_str(), "%d %d %d %lf", &year, &month, &day, &flux) ==
            4 &&
        IsDate(year, month - 1, day) && flux > 0.0) {
      data->days[ToDays({year, month - 1, day})].flux = flux;
    }
  }
}

// Lines like "2026 Dec 28     105           5          2"
void ReadOutlook(const std::string& text, SpaceWeather* data) {
  std::istringstream lines(text);
  for (std::string line; std::getline(lines, line);) {
    int year = 0;
    char name[4] = "";
    int day = 0;
    double flux = 0.0;
    int a = 0;
    double kp = 0.0;
    if (std::sscanf(line.c_str(), "%d %3s %d %lf %d %lf", &year, name, &day,
                    &flux, &a, &kp) != 6) {
      continue;
    }
    int month = 0;
    while (month < 12 && std::strncmp(MonthName(month), name, 3) != 0) ++month;
    if (!IsDate(year, month, day)) continue;
    SpaceWeather::Day& result = data->days[ToDays({year, month, day})];
    if (result.flux) continue;  // Already observed
    result = {flux, a, kp, true};
  }
}

struct File {
  const char* url;
  const char* name;
  void (*read)(const std::string& text, SpaceWeather* data);
};
// Observed values come before predictions, which don't replace them.
constexpr File kFiles[] = {
    {"https://services.swpc.noaa.gov/json/solar-cycle/"
     "observed-solar-cycle-indices.json",
     "observed-solar-cycle-indices.json", ReadObserved},
    {"https://services.swpc.noaa.gov/json/solar-cycle/"
     "predicted-solar-cycle.json",
     "predicted-solar-cycle.json", ReadPredicted},
    {"https://services.swpc.noaa.gov/text/daily-solar-indices.txt",
     "daily-solar-indices.txt", ReadPastDays},
    {"https://services.swpc.noaa.gov/text/27-day-outlook.txt",
     "27-day-outlook.txt", ReadOutlook},
    {"https://services.swpc.noaa.gov/products/"
     "noaa-planetary-k-index-forecast.json",
     "noaa-planetary-k-index-forecast.json", ReadKp}};

size_t Size(const SpaceWeather& data) {
  return data.months.size() + data.days.size() + data.kp.size();
}

std::string ReadFile(const fs::path& path) {
  std::error_code code;
  if (fs::file_size(path, code) > kLargestFile || code) return "";
  std::ifstream file(path, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(file)),
                     std::istreambuf_iterator<char>());
}

double Seconds() {
  return std::chrono::duration<double>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

}  // namespace

int SpaceWeather::Spots::R12() const {
  return std::clamp(static_cast<int>(std::lround(number * .6)), 1, 311);
}

SpaceWeatherStore::SpaceWeatherStore(std::string folder)
    : folder_(std::move(folder)), data_(std::make_shared<SpaceWeather>()) {
  Load();
}

SpaceWeatherStore::~SpaceWeatherStore() {
  cancelled_ = true;
  if (thread_.joinable()) thread_.join();
}

void SpaceWeatherStore::Load() {
  if (folder_.empty()) return;
  auto data = std::make_shared<SpaceWeather>();
  std::optional<int> oldest;
  for (const File& file : kFiles) {
    const fs::path path = fs::path(folder_) / file.name;
    std::error_code code;
    const auto written = fs::last_write_time(path, code);
    if (code) {
      oldest = 0;  // One is missing, so the others are old too.
      continue;
    }
    file.read(ReadFile(path), data.get());
    const auto age = std::chrono::duration_cast<std::chrono::minutes>(
        fs::file_time_type::clock::now() - written);
    const int time = CurrentTime() - static_cast<int>(age.count());
    oldest = oldest ? std::min(*oldest, time) : time;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  const bool empty = Size(*data) == 0;
  data_ = std::move(data);
  time_ = empty ? std::nullopt : oldest;
}

void SpaceWeatherStore::DownloadIfOld() {
  if (running_ || folder_.empty() || Seconds() < next_try_) return;
  next_try_ = Seconds() + 1800.0;
  const auto last = time();
  if (!last || CurrentTime() - *last >= kOld) Download();
}

void SpaceWeatherStore::Download() {
  if (running_ || folder_.empty()) return;
  if (thread_.joinable()) thread_.join();
  running_ = true;
  thread_ = std::thread([this] {
    std::string error;
    std::error_code code;
    fs::create_directories(folder_, code);
    for (const File& file : kFiles) {
      const fs::path path = fs::path(folder_) / file.name;
      const std::string part = path.string() + ".part";
      const int result = RunCurl(file.url, part, 60, cancelled_);
      if (cancelled_) {
        fs::remove(part, code);
        break;
      }
      SpaceWeather check;
      if (result == 0) file.read(ReadFile(part), &check);
      if (Size(check) > 0) {
        fs::rename(part, path, code);
        if (code) error = "Can't write " + path.string();
      } else if (result == -1) {
        error = "The program curl is missing, so NOAA's data can't be read.";
      } else if (result != 0) {
        error = "NOAA's website doesn't answer (curl error " +
                std::to_string(result) + ").";
      } else {
        error = "NOAA's file " + std::string(file.name) + " has changed.";
      }
      fs::remove(part, code);
      if (result == -1) break;
    }
    Load();
    {
      std::lock_guard<std::mutex> lock(mutex_);
      error_ = error;
    }
    running_ = false;
  });
}

std::shared_ptr<const SpaceWeather> SpaceWeatherStore::data() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return data_;
}

std::optional<int> SpaceWeatherStore::time() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return time_;
}

std::string SpaceWeatherStore::error() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return error_;
}

}  // namespace gui
