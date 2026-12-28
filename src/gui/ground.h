#ifndef ITURHFPROP_GUI_GROUND_H_
#define ITURHFPROP_GUI_GROUND_H_

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "place.h"

namespace gui {

// The electrical properties of the ground below an antenna.
struct Ground {
  double conductivity = 5.0;   // mS/m
  double permittivity = 13.0;  // Relative
};

inline bool operator==(const Ground& a, const Ground& b) {
  return a.conductivity == b.conductivity && a.permittivity == b.permittivity;
}

// kMap takes the ground from ITU's map, at the place of the antenna.
enum class GroundKind { kPoor, kAverage, kGood, kSea, kMap };
inline constexpr int kGroundKinds = 5;

const char* GroundName(GroundKind kind);

// Returns the ground of a kind. For kMap, this is average ground.
Ground GetGround(GroundKind kind);

// Returns ground with a conductivity from ITU's map. The map has no
// permittivity, so it follows from the conductivity of the other kinds.
Ground MakeGround(double conductivity);

// ITU's World Atlas of Ground Conductivities (Rec. ITU-R P.832), as a GeoJSON
// file. The program doesn't contain this map, because it belongs to ITU.
class GroundMap {
 public:
  // Returns null and an error if the text is not such a map.
  static std::shared_ptr<const GroundMap> Parse(const std::string& text,
                                                std::string* error);

  // Returns the conductivity in mS/m, or nothing at sea. A place just off the
  // coast has the ground of the coast, because the map is coarse.
  std::optional<double> Find(const Place& place) const;

  int areas() const { return static_cast<int>(areas_.size()); }

 private:
  friend class GroundMapReader;

  struct Ring {
    double south = 90.0;
    double north = -90.0;
    double east = -180.0;
    std::vector<float> points;  // Longitude, latitude, ...
  };
  struct Area {
    double conductivity = 0.0;
    std::vector<Ring> rings;
  };

  std::optional<double> FindExactly(const Place& place) const;

  std::vector<Area> areas_;
};

// Keeps the map in a file of the user, and gets it from ITU or another file.
class GroundMapStore {
 public:
  // Web page of the map, for people.
  static const char* Page();

  // `path` is where the map is kept. Without a path, it is only kept in memory.
  // Another file is read if that one doesn't exist.
  GroundMapStore(std::string path, const std::string& other_path);
  ~GroundMapStore();
  GroundMapStore(const GroundMapStore&) = delete;
  GroundMapStore& operator=(const GroundMapStore&) = delete;

  // These start work in the background, unless there is some already.
  void Download();
  void Import(const std::string& path);
  void Cancel() { cancelled_ = true; }
  // Deletes the file that this program keeps.
  void Remove();

  bool running() const { return running_; }
  // The megabytes of the download so far.
  double megabytes() const;
  std::shared_ptr<const GroundMap> map() const;
  // The result of the last work. It is an error if `failed` is true.
  std::string message(bool* failed) const;

 private:
  void Start(bool download, const std::string& path);
  // Reads the map from a file, and keeps a copy unless it is the kept file.
  bool Load(const std::string& path, std::string* error);
  void SetMessage(const std::string& message, bool failed);

  const std::string path_;
  std::thread thread_;
  std::atomic<bool> running_{false};
  std::atomic<bool> cancelled_{false};
  mutable std::mutex mutex_;  // Protects the members below.
  std::shared_ptr<const GroundMap> map_;
  std::string message_;
  bool failed_ = false;
};

}  // namespace gui

#endif  // ITURHFPROP_GUI_GROUND_H_
