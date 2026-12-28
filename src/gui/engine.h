#ifndef ITURHFPROP_GUI_ENGINE_H_
#define ITURHFPROP_GUI_ENGINE_H_

#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "antennas.h"
#include "ionosphere.h"
#include "p533.h"
#include "place.h"

namespace gui {

inline constexpr int kHours = 24;

// Everything that a prediction depends on, except the frequency and the hour.
struct Circuit {
  Place tx = {46.2292, 6.125};
  Place rx = {51.5208, -0.125};
  int year = 2027;
  int month = 0;  // 0 is January
  int ssn = 49;   // Smoothed sunspot number on the scale of P.533 (R12)
  double watts = 100.0;
  double bandwidth = 2700.0;    // Hz
  double snr_needed = 10.0;     // dB
  double noise = kResidential;  // Man-made noise, see noise.h
  bool long_path = false;
  AntennaChoice tx_antenna;
  AntennaChoice rx_antenna;
  bool tx_turns = true;     // The antenna turns towards the receiver.
  double tx_heading = 0.0;  // Degrees, if it doesn't turn
};

bool operator==(const Circuit& a, const Circuit& b);
inline bool operator!=(const Circuit& a, const Circuit& b) { return !(a == b); }

struct Prediction {
  bool valid = false;
  float snr = 0.0f;          // Monthly median, dB
  float snr_low = 0.0f;      // Exceeded on 90% of days, dB
  float snr_high = 0.0f;     // Exceeded on 10% of days, dB
  float reliability = 0.0f;  // %
  float field = 0.0f;        // dB(1 uV/m)
  float power = 0.0f;        // Received power, dBm
  float muf = 0.0f;          // Operational MUF, MHz: median, 90% and 10%
  float muf_low = 0.0f;
  float muf_high = 0.0f;
};

// P.533 only has whole hours. Between them, the values change evenly: `share`
// is 0 at the time of `a` and 1 at the time of `b`.
Prediction Blend(const Prediction& a, const Prediction& b, double share);

struct ModeResult {
  std::string name;  // For example, 2F2
  double muf;        // MHz
  double elevation;  // Degrees
  double height;     // km
  double field;      // dB(1 uV/m)
  bool dominant;
};

// More about one frequency and hour.
struct Details {
  Prediction prediction;
  double distance = 0.0;     // km
  double tx_bearing = 0.0;   // Degrees
  double rx_bearing = 0.0;   // Degrees
  double elevation = 0.0;    // Degrees, of the strongest mode
  double noise = 0.0;        // dB above kTb
  std::string noise_source;  // The strongest source
  std::vector<ModeResult> modes;
};

using Day = std::array<Prediction, kHours>;  // By hour UTC, from 0 to 23

inline constexpr int kDayMinutes = kHours * 60;
Prediction AtMinute(const Day& day, int minute);

struct PathResult {
  Circuit circuit;
  std::vector<double> chart_mhz;
  std::vector<Day> chart;
  std::vector<double> band_mhz;
  std::vector<Day> bands;
};

struct MapResult {
  static constexpr int kStep = 3;  // Degrees
  static constexpr int kColumns = 360 / kStep;
  static constexpr int kRows = 180 / kStep + 1;

  Circuit circuit;
  double mhz = 0.0;
  double hour = 0.0;  // UTC
  // From 90 S to 90 N and from 180 W to 177 E.
  std::vector<Prediction> cells;

  const Prediction& At(int row, int column) const {
    return cells[row * kColumns + column];
  }
};

// The map at a minute of the day, from the maps of the hours around it.
std::shared_ptr<const MapResult> Blend(
    const std::shared_ptr<const MapResult>& before,
    const std::shared_ptr<const MapResult>& after, int minute);

// The ionosphere between the transmitter and another place, from the side.
struct ProfileResult {
  struct Sample {
    double km;
    Prediction prediction;
  };
  // How one frequency arrives at the end of the slice
  struct Frequency {
    double mhz = 0.0;
    Prediction prediction;
    std::string p533_hops;           // The strongest mode of P.533, or empty
    std::optional<Arrival> arrival;  // The ray to draw, if one arrives
    Ray missed;  // Without an arrival, a ray that shows where the signal goes
    std::optional<double> skip;  // The nearest landing of any ray, km
  };

  Circuit circuit;    // The end of the slice is its receiver.
  double hour = 0.0;  // UTC
  double km = 0.0;
  double bearing = 0.0;  // Degrees
  std::shared_ptr<const Ionosphere> ionosphere;
  // For the chosen frequency
  Frequency chosen;
  std::vector<Ray> fan;         // At many angles
  std::vector<Sample> samples;  // Along the ground
  std::vector<Frequency> bands;

  Place At(double distance) const {
    return Travel(circuit.tx, bearing, distance);
  }
};

// The tables of P.533 and P.372 for one month. Only read after loading.
class MonthData {
 public:
  // Returns null and sets `error` if a file is missing.
  static std::shared_ptr<const MonthData> Load(const std::string& folder,
                                               int month, std::string* error);
  ~MonthData();
  MonthData(const MonthData&) = delete;
  MonthData& operator=(const MonthData&) = delete;

  const PathData& path() const { return path_; }

 private:
  MonthData() = default;
  PathData path_ = {};
};

// Runs P533 for one thread.
class Predictor {
 public:
  Predictor(const MonthData& data, const Circuit& circuit);

  Prediction Predict(const Place& rx, double mhz, int hour,
                     const GainTable& tx_gain, const GainTable& rx_gain);
  // The complete results of the last Predict().
  const PathData& path() const { return path_; }

 private:
  Circuit circuit_;
  PathData path_;
  TurnedAntenna tx_antenna_;
  TurnedAntenna rx_antenna_;
};

// Runs one task at a time in the background. A new task replaces the old one.
class Background {
 public:
  using Task = std::function<void(const std::atomic<bool>& cancelled,
                                  std::atomic<int>* done)>;

  ~Background() { Stop(); }
  // `steps` is the value of `done` at the end, to show the progress.
  void Start(int steps, Task task);
  void Stop();
  bool running() const { return running_; }
  float progress() const { return static_cast<float>(done_) / steps_; }

 private:
  std::thread thread_;
  std::atomic<bool> cancelled_{false};
  std::atomic<bool> running_{false};
  std::atomic<int> done_{0};
  int steps_ = 1;
};

// Calculates in the background. Call the public functions from one thread.
class Engine {
 public:
  explicit Engine(std::string data_folder);

  void StartPath(const Circuit& circuit, const std::vector<double>& band_mhz);
  void StartMap(const Circuit& circuit, double mhz, int hour);
  // `circuit.rx` is the end of the slice. `hour` can be between whole hours.
  void StartProfile(const Circuit& circuit, double mhz, double hour,
                    const std::vector<double>& band_mhz);

  // The newest complete results, or null.
  std::shared_ptr<const PathResult> path_result() const;
  std::shared_ptr<const MapResult> map_result() const;
  std::shared_ptr<const ProfileResult> profile_result() const;
  std::string error() const;

  // Calculates at once, for one frequency and hour.
  Details GetDetails(const Circuit& circuit, double mhz, int hour);
  Day GetDay(const Circuit& circuit, double mhz);

  const Background& path_task() const { return path_task_; }
  const Background& map_task() const { return map_task_; }
  const Background& profile_task() const { return profile_task_; }

 private:
  std::shared_ptr<const MonthData> GetMonth(int month);
  std::shared_ptr<const GainTable> GetGain(const AntennaChoice& choice,
                                           double mhz);

  std::string data_folder_;
  mutable std::mutex mutex_;  // Guards the results, the error and the caches.
  std::mutex load_mutex_;     // Held while loading a month.
  std::shared_ptr<const PathResult> path_result_;
  std::shared_ptr<const MapResult> map_result_;
  std::shared_ptr<const ProfileResult> profile_result_;
  std::string error_;
  std::vector<std::pair<int, std::shared_ptr<const MonthData>>> months_;
  struct Gain {
    AntennaChoice choice;
    double mhz;
    std::shared_ptr<const GainTable> table;
  };
  std::vector<Gain> gains_;
  // Last, so that the tasks stop before the other members go.
  Background path_task_;
  Background map_task_;
  Background profile_task_;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_ENGINE_H_
