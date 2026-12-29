#ifndef HELIOHOP_SHELL_SHELL_H_
#define HELIOHOP_SHELL_SHELL_H_

#include <optional>
#include <string>
#include <vector>

#include "engine.h"
#include "ground.h"
#include "sky.h"
#include "space_weather.h"
#include "terminal.h"
#include "values.h"

namespace shell {

// Understands the commands and prints the results.
class Shell {
 public:
  // `ground_path` and `noaa_folder` are shared with the window program.
  Shell(Terminal* terminal, const std::string& data_folder,
        const std::string& ground_path, const std::string& noaa_folder);

  // Runs one command. Returns false and prints the reason if it fails.
  bool Run(const std::string& line);
  bool finished() const { return finished_; }

  // Asks for the most important settings.
  void Setup();

  // The settings are a file of commands.
  bool Load(const std::string& path);
  bool Save(const std::string& path) const;

 private:
  using Words = std::vector<std::string>;
  struct Command {
    const char* name;
    const char* usage;
    const char* help;
    void (Shell::*run)(const Words& words, const std::string& rest);
  };
  static const std::vector<Command>& Commands();

  // The settings
  void SetPlace(bool tx, const std::string& text);
  void DoTx(const Words&, const std::string& rest) { SetPlace(true, rest); }
  void DoRx(const Words&, const std::string& rest) { SetPlace(false, rest); }
  void DoPower(const Words& words, const std::string&);
  void DoAntenna(const Words& words, const std::string& rest);
  void DoGround(const Words& words, const std::string&);
  void DoHeading(const Words& words, const std::string&);
  void DoNoise(const Words& words, const std::string& rest);
  void DoMode(const Words& words, const std::string& rest);
  void DoBandwidth(const Words& words, const std::string&);
  void DoSnr(const Words& words, const std::string&);
  void DoPath(const Words& words, const std::string&);
  void DoBands(const Words& words, const std::string&);
  void DoDate(const Words& words, const std::string&);
  void DoTime(const Words& words, const std::string&);
  void DoNow(const Words& words, const std::string&);
  void DoClock(const Words& words, const std::string&);
  void DoSunspots(const Words& words, const std::string&);
  void DoColor(const Words& words, const std::string&);

  // The results
  void DoShow(const Words& words, const std::string&);
  void DoHour(const Words& words, const std::string&);
  void DoTable(const Words& words, const std::string&);
  void DoDay(const Words& words, const std::string&);
  void DoHops(const Words& words, const std::string&);
  void DoMap(const Words& words, const std::string&);
  void DoExport(const Words& words, const std::string& rest);

  // Others
  void DoUpdate(const Words& words, const std::string&);
  void DoGroundMap(const Words& words, const std::string& rest);
  void DoSetup(const Words&, const std::string&) { Setup(); }
  void DoHelp(const Words& words, const std::string&);
  void DoQuit(const Words&, const std::string&) { finished_ = true; }

  // Completes the circuit: the month, the sunspot number and the ground.
  gui::Circuit Prepare();
  // Prints what the results are for.
  void PrintTitle(const gui::Circuit& circuit, const std::string& what) const;
  // Runs for every band, on several threads.
  std::vector<gui::Day> Predict(const gui::Circuit& circuit,
                                const std::vector<double>& bands);
  void WaitForNoaa();
  void CheckEngine() const;
  double Frequency(const Words& words, size_t index) const;
  gui::Metric ParseMetric(const Words& words, size_t index) const;

  int Offset() const { return local_ ? gui::LocalOffset(time_) : 0; }
  int ToShown(int time) const {
    return time + (local_ ? gui::LocalOffset(time) : 0);
  }
  void SetShown(int shown);
  const char* ZoneName() const { return local_ ? "local time" : "UTC"; }
  // The hour UTC of each hour of the shown day, and its name
  int ColumnHour(int column) const;
  std::string HourName(int hour) const;

  Terminal* const terminal_;
  gui::Engine engine_;
  gui::GroundMapStore ground_maps_;
  gui::SpaceWeatherStore space_weather_;

  gui::Circuit circuit_;
  std::string tx_text_ = "JN36bf";
  std::string rx_text_ = "IO91wm";
  gui::GroundKind tx_ground_ = gui::GroundKind::kAverage;
  gui::GroundKind rx_ground_ = gui::GroundKind::kAverage;
  std::vector<double> bands_ = {3.7, 7.1, 14.2, 21.25, 28.5};
  int time_ = gui::CurrentTime();  // UTC, see sky.h
  bool time_set_ = false;          // Otherwise it is the current time.
  bool local_ = false;
  std::optional<int> own_spots_;  // Otherwise from NOAA
  bool finished_ = false;
};

// Splits a line at its spaces.
std::vector<std::string> Split(const std::string& line);

}  // namespace shell

#endif  // HELIOHOP_SHELL_SHELL_H_
