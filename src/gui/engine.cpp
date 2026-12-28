#include "engine.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "common.h"

namespace gui {
namespace {

constexpr double kNearKm = 10.0;  // P533 needs some distance.

// Calls work(worker, i) for each i below `count` on several threads.
// make_worker() runs once on each thread.
template <typename MakeWorker, typename Work>
void ParallelFor(int count, const std::atomic<bool>& cancelled,
                 std::atomic<int>* done, MakeWorker make_worker, Work work) {
  // One thread stays free for the user interface.
  const int threads = std::clamp(
      static_cast<int>(std::thread::hardware_concurrency()) - 1, 1, 16);
  std::atomic<int> next{0};
  const auto run = [&] {
    auto worker = make_worker();
    for (int i = next++; i < count && !cancelled; i = next++) {
      work(worker.get(), i);
      ++*done;
    }
  };
  std::vector<std::thread> pool;
  for (int i = 1; i < threads; ++i) pool.emplace_back(run);
  run();
  for (std::thread& thread : pool) thread.join();
}

float ToFloat(double value) { return static_cast<float>(value); }

}  // namespace

bool operator==(const Circuit& a, const Circuit& b) {
  return a.tx == b.tx && a.rx == b.rx && a.year == b.year &&
         a.month == b.month && a.ssn == b.ssn && a.watts == b.watts &&
         a.bandwidth == b.bandwidth && a.snr_needed == b.snr_needed &&
         a.noise == b.noise && a.long_path == b.long_path &&
         a.tx_antenna == b.tx_antenna && a.rx_antenna == b.rx_antenna &&
         a.tx_turns == b.tx_turns && a.tx_heading == b.tx_heading;
}

// ---- MonthData
// ---------------------------------------------------------------

std::shared_ptr<const MonthData> MonthData::Load(const std::string& folder,
                                                 int month,
                                                 std::string* error) {
  std::shared_ptr<MonthData> data(new MonthData);
  PathData* path = &data->path_;
  if (AllocatePathMemory(path) != kRtnAllocateP533Ok) {
    *error = "There isn't enough memory.";
    return nullptr;
  }
  // FreePathMemory() expects antennas.
  IsotropicPattern(&path->a_tx, 0.0, true);
  IsotropicPattern(&path->a_rx, 0.0, true);
  path->month = month;
  // The library builds file names in arrays of 256 characters.
  std::string name = folder;
  if (name.size() > 200) {
    *error = "The path of the data folder is too long: " + folder;
    return nullptr;
  }
  if (ReadP1239(path, name.c_str()) != kRtnReadP1239Ok ||
      ReadIonParametersBin(month, path->fof2, path->m3kf2, name.data(), true) !=
          kRtnReadIonParaOk ||
      ReadFamDud(&path->noise_p, name.c_str(), month) != kRtnReadFamdudOk) {
    *error = "Can't read the data files in " + folder;
    return nullptr;
  }
  return data;
}

MonthData::~MonthData() {
  if (path_.a_tx.pattern != nullptr) FreePathMemory(&path_);
}

// ---- Predictor
// ---------------------------------------------------------------

Predictor::Predictor(const MonthData& data, const Circuit& circuit)
    : circuit_(circuit), path_(data.path()) {
  path_.year = circuit.year;
  path_.month = circuit.month;
  path_.ssn = circuit.ssn;
  path_.txpower = 10.0 * std::log10(circuit.watts / 1000.0);
  path_.bw = circuit.bandwidth;
  path_.snrr = circuit.snr_needed;
  path_.snrxxp = 90;
  path_.modulation = kAnalog;
  path_.sorl = circuit.long_path ? kLongPath : kShortPath;
  path_.noise_p.man_made_noise = circuit.noise;
  path_.l_tx = {circuit.tx.lat * kDegToRad, circuit.tx.lng * kDegToRad};
}

Prediction Predictor::Predict(const Place& rx, double mhz, int hour,
                              const GainTable& tx_gain,
                              const GainTable& rx_gain) {
  Prediction result;
  const double km = DistanceKm(circuit_.tx, rx);
  if (km < kNearKm || km > kPi * kEarthRadius - kNearKm) return result;
  path_.l_rx = {rx.lat * kDegToRad, rx.lng * kDegToRad};
  path_.frequency = mhz;
  path_.hour = (hour + kHours - 1) % kHours;  // 0 is 01 UTC.
  const double turn = circuit_.long_path ? 180.0 : 0.0;
  tx_antenna_.Turn(tx_gain,
                   circuit_.tx_turns ? BearingDegrees(circuit_.tx, rx) + turn
                                     : circuit_.tx_heading,
                   &path_.a_tx);
  rx_antenna_.Turn(rx_gain, BearingDegrees(rx, circuit_.tx) + turn,
                   &path_.a_rx);
  if (P533(&path_) != kRtnP533Ok || !std::isfinite(path_.snr)) return result;
  result.valid = true;
  result.snr = ToFloat(path_.snr);
  result.snr_low = ToFloat(path_.snr - path_.dl_sn);
  result.snr_high = ToFloat(path_.snr + path_.du_sn);
  result.reliability = ToFloat(path_.bcr);
  result.field = ToFloat(path_.ep);
  result.power = ToFloat(path_.pr + 30.0);
  result.muf = ToFloat(path_.opmuf);
  result.muf_low = ToFloat(path_.opmuf90);
  result.muf_high = ToFloat(path_.opmuf10);
  return result;
}

// ---- Background
// --------------------------------------------------------------

void Background::Start(int steps, Task task) {
  Stop();
  cancelled_ = false;
  done_ = 0;
  steps_ = std::max(1, steps);
  running_ = true;
  thread_ = std::thread([this, task = std::move(task)] {
    task(cancelled_, &done_);
    running_ = false;
  });
}

void Background::Stop() {
  cancelled_ = true;
  if (thread_.joinable()) thread_.join();
}

// ---- Engine
// ------------------------------------------------------------------

Engine::Engine(std::string data_folder)
    : data_folder_(std::move(data_folder)) {}

std::shared_ptr<const MonthData> Engine::GetMonth(int month) {
  std::lock_guard<std::mutex> loading(load_mutex_);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [number, data] : months_) {
      if (number == month) return data;
    }
  }
  std::string error;
  auto data = MonthData::Load(data_folder_, month, &error);
  std::lock_guard<std::mutex> lock(mutex_);
  error_ = error;
  if (data != nullptr) {
    if (months_.size() >= 3) months_.erase(months_.begin());
    months_.emplace_back(month, data);
  }
  return data;
}

std::shared_ptr<const GainTable> Engine::GetGain(const AntennaChoice& choice,
                                                 double mhz) {
  // Only the horizontal and vertical antennas depend on the frequency.
  const bool fixed = choice.kind == AntennaKind::kIsotropic ||
                     choice.kind == AntennaKind::kFile;
  const double key = fixed ? 0.0 : mhz;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const Gain& gain : gains_) {
      if (gain.mhz == key && gain.choice == choice) return gain.table;
    }
  }
  auto table = MakeGainTable(choice, mhz);
  std::lock_guard<std::mutex> lock(mutex_);
  if (table == nullptr) {
    error_ = "Can't read a type 13 pattern from " + choice.file;
    return nullptr;
  }
  if (gains_.size() >= 200) gains_.erase(gains_.begin());
  gains_.push_back({choice, key, table});
  return table;
}

void Engine::StartPath(const Circuit& circuit,
                       const std::vector<double>& band_mhz) {
  auto result = std::make_shared<PathResult>();
  result->circuit = circuit;
  for (int mhz = 2; mhz <= 30; ++mhz) result->chart_mhz.push_back(mhz);
  result->band_mhz = band_mhz;
  result->chart.resize(result->chart_mhz.size());
  result->bands.resize(band_mhz.size());
  const int charts = static_cast<int>(result->chart.size());
  const int count = charts + static_cast<int>(band_mhz.size());
  path_task_.Start(
      count, [this, result, charts, count](const std::atomic<bool>& cancelled,
                                           std::atomic<int>* done) {
        const Circuit& circuit = result->circuit;
        const auto month = GetMonth(circuit.month);
        if (month == nullptr) return;
        std::atomic<bool> failed{false};
        ParallelFor(
            count, cancelled, done,
            [&] { return std::make_unique<Predictor>(*month, circuit); },
            [&](Predictor* predictor, int i) {
              const bool chart = i < charts;
              const double mhz =
                  chart ? result->chart_mhz[i] : result->band_mhz[i - charts];
              Day& day = chart ? result->chart[i] : result->bands[i - charts];
              const auto tx = GetGain(circuit.tx_antenna, mhz);
              const auto rx = GetGain(circuit.rx_antenna, mhz);
              if (tx == nullptr || rx == nullptr) {
                failed = true;
                return;
              }
              for (int hour = 0; hour < kHours; ++hour) {
                day[hour] = predictor->Predict(circuit.rx, mhz, hour, *tx, *rx);
              }
            });
        if (cancelled) return;
        std::lock_guard<std::mutex> lock(mutex_);
        path_result_ = result;
        if (!failed) error_.clear();
      });
}

void Engine::StartMap(const Circuit& circuit, double mhz, int hour) {
  auto result = std::make_shared<MapResult>();
  result->circuit = circuit;
  result->mhz = mhz;
  result->hour = hour;
  result->cells.resize(MapResult::kRows * MapResult::kColumns);
  map_task_.Start(MapResult::kRows, [this, result](
                                        const std::atomic<bool>& cancelled,
                                        std::atomic<int>* done) {
    const Circuit& circuit = result->circuit;
    const auto month = GetMonth(circuit.month);
    if (month == nullptr) return;
    const auto tx = GetGain(circuit.tx_antenna, result->mhz);
    const auto rx = GetGain(circuit.rx_antenna, result->mhz);
    if (tx == nullptr || rx == nullptr) return;
    ParallelFor(
        MapResult::kRows, cancelled, done,
        [&] { return std::make_unique<Predictor>(*month, circuit); },
        [&](Predictor* predictor, int row) {
          // The bearing isn't defined at the poles.
          const double lat =
              std::clamp(row * MapResult::kStep - 90.0, -89.5, 89.5);
          for (int column = 0; column < MapResult::kColumns; ++column) {
            if (cancelled) return;
            const Place place = {lat, column * MapResult::kStep - 180.0};
            result->cells[row * MapResult::kColumns + column] =
                predictor->Predict(place, result->mhz, result->hour, *tx, *rx);
          }
        });
    if (cancelled) return;
    std::lock_guard<std::mutex> lock(mutex_);
    map_result_ = result;
  });
}

std::shared_ptr<const PathResult> Engine::path_result() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return path_result_;
}

std::shared_ptr<const MapResult> Engine::map_result() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return map_result_;
}

std::string Engine::error() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return error_;
}

Day Engine::GetDay(const Circuit& circuit, double mhz) {
  Day day;
  const auto month = GetMonth(circuit.month);
  const auto tx = GetGain(circuit.tx_antenna, mhz);
  const auto rx = GetGain(circuit.rx_antenna, mhz);
  if (month == nullptr || tx == nullptr || rx == nullptr) return day;
  Predictor predictor(*month, circuit);
  for (int hour = 0; hour < kHours; ++hour) {
    day[hour] = predictor.Predict(circuit.rx, mhz, hour, *tx, *rx);
  }
  return day;
}

Details Engine::GetDetails(const Circuit& circuit, double mhz, int hour) {
  Details details;
  const auto month = GetMonth(circuit.month);
  const auto tx = GetGain(circuit.tx_antenna, mhz);
  const auto rx = GetGain(circuit.rx_antenna, mhz);
  if (month == nullptr || tx == nullptr || rx == nullptr) return details;
  Predictor predictor(*month, circuit);
  details.prediction = predictor.Predict(circuit.rx, mhz, hour, *tx, *rx);
  if (!details.prediction.valid) return details;

  const PathData& path = predictor.path();
  const double turn = circuit.long_path ? 180.0 : 0.0;
  details.distance = path.distance;
  details.tx_bearing =
      std::fmod(BearingDegrees(circuit.tx, circuit.rx) + turn, 360.0);
  details.rx_bearing =
      std::fmod(BearingDegrees(circuit.rx, circuit.tx) + turn, 360.0);
  const NoiseParams& noise = path.noise_p;
  details.noise = noise.fam_t;
  details.noise_source = noise.fa_a >= noise.fa_m && noise.fa_a >= noise.fa_g
                             ? "atmospheric"
                         : noise.fa_m >= noise.fa_g ? "man-made"
                                                    : "galactic";
  details.elevation = path.ele * kRadToDeg;
  // Longer paths don't use separate modes.
  if (path.distance > 7000.0) return details;
  const auto add = [&](const Mode& mode, int hops, const char* layer) {
    if (mode.bmuf <= 0.0 || mode.ele <= 0.0 || mode.ew < -200.0) return;
    const bool dominant = path.dm_ptr == &mode;
    if (dominant) details.elevation = mode.ele * kRadToDeg;
    details.modes.push_back({std::to_string(hops) + layer, mode.bmuf,
                             mode.ele * kRadToDeg, mode.hr, mode.ew, dominant});
  };
  for (int i = 0; i < kMaxEmds; ++i) add(path.md_e[i], i + 1, "E");
  for (int i = 0; i < kMaxF2Mds; ++i) add(path.md_f2[i], i + 1, "F2");
  // P.533 only stores the height of F2 modes up to 4,000 km, but the angle
  // follows from it on every path.
  for (ModeResult& mode : details.modes) {
    if (mode.height > 0.0) continue;
    const double half_hop =
        path.distance / std::stoi(mode.name) / (2.0 * kEarthRadius);
    const double angle = mode.elevation * kPi / 180.0;
    mode.height = kEarthRadius / (std::cos(half_hop) -
                                  std::tan(angle) * std::sin(half_hop)) -
                  kEarthRadius;
  }
  return details;
}

}  // namespace gui
