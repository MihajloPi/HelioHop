#ifndef ITURHFPROP_GUI_SPACE_WEATHER_H_
#define ITURHFPROP_GUI_SPACE_WEATHER_H_

#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace gui {

// What NOAA's Space Weather Prediction Center publishes about the Sun and the
// magnetic field of the Earth.
struct SpaceWeather {
  struct Spots {
    double number;  // Smoothed over a year, on the scale since 2015
    bool predicted;
    // On the older scale of P.533 (ITU-R P.371-9), within its limits
    int R12() const;
  };
  struct Day {
    std::optional<double> flux;  // At 10.7 cm
    std::optional<int> a;
    std::optional<double> kp;  // The largest one
    bool forecast = false;
  };
  struct Kp {
    double value;
    bool forecast;
  };

  std::map<int, Spots> months;  // By year * 12 + month, with 0 for January
  std::map<int, Day> days;      // By the day, see sky.h
  std::map<int, Kp> kp;         // By the start of each 3 hours, in minutes
};

// Keeps NOAA's files in a folder and downloads them again.
class SpaceWeatherStore {
 public:
  // Without a folder, there is no data.
  explicit SpaceWeatherStore(std::string folder);
  ~SpaceWeatherStore();
  SpaceWeatherStore(const SpaceWeatherStore&) = delete;
  SpaceWeatherStore& operator=(const SpaceWeatherStore&) = delete;

  // Starts a download in the background, unless there is one already.
  void Download();
  // The same, but only if the files are older than some hours.
  void DownloadIfOld();

  bool running() const { return running_; }
  // Never null
  std::shared_ptr<const SpaceWeather> data() const;
  // When the files came from NOAA, in minutes, see sky.h
  std::optional<int> time() const;
  std::string error() const;

 private:
  void Load();

  const std::string folder_;
  std::thread thread_;
  std::atomic<bool> running_{false};
  std::atomic<bool> cancelled_{false};
  double next_try_ = 0.0;     // Seconds of a steady clock
  mutable std::mutex mutex_;  // Protects the members below.
  std::shared_ptr<const SpaceWeather> data_;
  std::optional<int> time_;
  std::string error_;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_SPACE_WEATHER_H_
