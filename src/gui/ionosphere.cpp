#include "ionosphere.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "common.h"

namespace gui {
namespace {

constexpr double kPeakE = 110.0;      // km
constexpr double kPeakF1 = 190.0;     // km
constexpr size_t kMostLandings = 40;  // Then a ray is too weak to matter.

double Parabola(double critical, double peak, double half, double height) {
  const double x = (height - peak) / half;
  return critical * critical * std::max(0.0, 1.0 - x * x);
}

// The square of the plasma frequency at a height
double SquaredPlasma(const Layers& layers, double height) {
  double value = Parabola(layers.foe, kPeakE, 20.0, height);
  const bool below_peak = height < layers.hmf2;
  if (height > kPeakE && below_peak) {  // The valley above the E layer
    value = std::max(value, .8 * layers.foe * layers.foe);
  }
  if (layers.fof1 > 0.0) {
    if (height < kPeakF1) {
      value = std::max(value, Parabola(layers.fof1, kPeakF1, 50.0, height));
    } else if (below_peak) {
      value = std::max(value, layers.fof1 * layers.fof1);
    }
  }
  const double half = .4 * layers.hmf2;
  if (below_peak) {
    return std::max(value, Parabola(layers.fof2, layers.hmf2, half, height));
  }
  const double fall = std::cosh((height - layers.hmf2) / (.9 * half));
  return std::max(value, layers.fof2 * layers.fof2 / (fall * fall));
}

// P.533 has an empirical MUF. On hops of about 1,000 km, it is higher than that
// of these layers by up to 12%. This is the mean difference on 270 random
// paths, so that the rays end at the same frequency as P.533.
double MufCorrection(double hop) {
  constexpr double kPoints[][2] = {{0.0, 1.0},     {800.0, 1.11},
                                   {1300.0, 1.12}, {1800.0, 1.075},
                                   {2300.0, 1.05}, {3000.0, 1.0}};
  for (size_t i = 1; i < std::size(kPoints); ++i) {
    const auto& a = kPoints[i - 1];
    const auto& b = kPoints[i];
    if (hop < b[0]) {
      return a[1] + (b[1] - a[1]) * (hop - a[0]) / (b[0] - a[0]);
    }
  }
  return 1.0;
}

std::string NameHops(const Ray& ray, int hops) {
  int e = 0;
  for (int i = 0; i < hops; ++i) e += ray.landings[i].apex < 135.0;
  const int f = hops - e;
  std::string name;
  if (e > 0) name = std::to_string(e) + "E";
  if (f > 0) name += (e > 0 ? " " : "") + std::to_string(f) + "F2";
  return name;
}

}  // namespace

Layers MakeLayers(const ControlPt& point, const Place& place, int ssn) {
  Layers layers;
  layers.foe = std::max(point.foe, .1);
  layers.fof2 = std::max(point.fof2, .1);
  layers.gyro = point.fh[1];
  layers.zenith = point.sun.sza * kRadToDeg;

  // F1: ITU-R P.1239, from the geomagnetic latitude
  const double lat = place.lat * kDegToRad;
  const double pole = 78.3 * kDegToRad;
  const double sine = std::sin(pole) * std::sin(lat) +
                      std::cos(pole) * std::cos(lat) *
                          std::cos((-69.0 - place.lng) * kDegToRad);
  const double m =
      std::fabs(std::asin(std::clamp(sine, -1.0, 1.0))) * kRadToDeg;
  const double low = 50.0 + .348 * m;
  const double limit = low + .01 * (38.7 + .509 * m - low) * ssn;
  if (layers.zenith <= std::min(limit, 89.0)) {
    const double f0 = 4.35 + .0058 * m - .00012 * m * m;
    const double f100 = 5.35 + .011 * m - .00023 * m * m;
    const double n = .093 + .00461 * m - .000054 * m * m + .00031 * ssn;
    layers.fof1 = (f0 + .01 * (f100 - f0) * ssn) *
                  std::pow(std::cos(layers.zenith * kDegToRad), n);
  }
  // Without a peak of its own, F1 is a part of the F2 layer.
  if (layers.fof1 >= layers.fof2) layers.fof1 = 0.0;

  // The height of the F2 peak: Bradley and Dudeney
  const double ratio = std::max(1.7, layers.fof2 / layers.foe);
  layers.hmf2 = std::clamp(
      1490.0 / (std::max(point.m3kf2, 1.0) + .18 / (ratio - 1.4)) - 176.0,
      200.0, 500.0);
  return layers;
}

Ionosphere::Ionosphere(double km, const std::vector<Layers>& columns)
    : km_(km),
      column_km_(km / (static_cast<double>(columns.size()) - 1.0)),
      rows_(static_cast<int>(kTop / kHeightStep) + 1),
      columns_(columns),
      cells_(columns.size() * rows_) {
  const int count = static_cast<int>(columns.size());
  for (int c = 0; c < count; ++c) {
    for (int r = 0; r < rows_; ++r) {
      // The mean over 8 km, because the parabolas have corners
      double sum = 0.0;
      for (int i = -2; i <= 2; ++i) {
        sum += SquaredPlasma(columns[c], std::max(0.0, (r + i) * kHeightStep));
      }
      cells_[c * rows_ + r].squared = static_cast<float>(sum / 5.0);
    }
  }
  for (int c = 0; c < count; ++c) {
    for (int r = 0; r < rows_; ++r) {
      const int above = std::min(r + 1, rows_ - 1);
      const int below = std::max(r - 1, 0);
      const int next = std::min(c + 1, count - 1);
      const int last = std::max(c - 1, 0);
      Cell& cell = cells_[c * rows_ + r];
      cell.up = static_cast<float>((cells_[c * rows_ + above].squared -
                                    cells_[c * rows_ + below].squared) /
                                   ((above - below) * kHeightStep));
      cell.along = static_cast<float>((cells_[next * rows_ + r].squared -
                                       cells_[last * rows_ + r].squared) /
                                      ((next - last) * column_km_));
    }
  }
}

const Layers& Ionosphere::At(double km) const {
  const int last = static_cast<int>(columns_.size()) - 1;
  return columns_[std::clamp(static_cast<int>(std::lround(km / column_km_)), 0,
                             last)];
}

Layers Ionosphere::Between(double km) const {
  const double column = std::clamp(km / column_km_, 0.0,
                                   static_cast<double>(columns_.size()) - 1.0);
  const int c =
      std::min(static_cast<int>(column), static_cast<int>(columns_.size()) - 2);
  Layers result = columns_[c];
  for (double Layers::* const value :
       {&Layers::foe, &Layers::fof2, &Layers::hmf2, &Layers::zenith}) {
    result.*value += (columns_[c + 1].*value - result.*value) * (column - c);
  }
  return result;
}

Ionosphere::Cell Ionosphere::Between(double km, double height) const {
  const double column = std::clamp(km / column_km_, 0.0,
                                   static_cast<double>(columns_.size()) - 1.0);
  const double row = std::clamp(height / kHeightStep, 0.0, rows_ - 1.0);
  const int c =
      std::min(static_cast<int>(column), static_cast<int>(columns_.size()) - 2);
  const int r = std::min(static_cast<int>(row), rows_ - 2);
  const float x = static_cast<float>(column - c);
  const float y = static_cast<float>(row - r);
  const Cell* a = &cells_[c * rows_ + r];
  const Cell* b = a + rows_;
  const auto mix = [&](float Cell::* value) {
    const float left = a[0].*value + (a[1].*value - a[0].*value) * y;
    const float right = b[0].*value + (b[1].*value - b[0].*value) * y;
    return left + (right - left) * x;
  };
  return {mix(&Cell::squared), mix(&Cell::up), mix(&Cell::along)};
}

double Ionosphere::PlasmaFrequency(double km, double height) const {
  return std::sqrt(std::max(0.0f, Between(km, height).squared));
}

// The square of the refractive index is n^2 = 1 - (plasma frequency / f)^2.
// With the group path as the step, the ray moves like a body in the potential
// -n^2 / 2, so nothing becomes infinite where it turns around.
Ray Ionosphere::Trace(double mhz, double elevation, double range,
                      bool keep_points, double step) const {
  // The hop to a mirror at a height of 300 km
  const double cosine = std::cos(elevation * kDegToRad);
  const double hop =
      2.0 * kEarthRadius *
      (std::acos(kEarthRadius / (kEarthRadius + 300.0) * cosine) -
       elevation * kDegToRad);
  const double shift =
      columns_.front().gyro / 2.0 * std::max(0.0, 1.0 - hop / 4000.0);
  const double effective = std::max(.5, mhz - shift) / MufCorrection(hop);
  const double weight = .5 / (effective * effective);
  Ray ray;
  double r = kEarthRadius;
  double angle = 0.0;
  double up = std::sin(elevation * kDegToRad);
  double spin = kEarthRadius * cosine;
  double apex = 0.0;
  const auto save = [&] {
    if (!keep_points) return;
    ray.points.push_back({static_cast<float>(angle * kEarthRadius),
                          static_cast<float>(r - kEarthRadius)});
  };
  const auto push = [&](double share) {
    double rise = spin * spin / (r * r * r);
    const double height = r - kEarthRadius;
    if (height > 60.0) {  // There is no plasma below.
      const Cell cell = Between(angle * kEarthRadius, height);
      rise -= cell.up * weight;
      spin -= cell.along * kEarthRadius * weight * step * share;
    }
    up += rise * step * share;
  };
  save();
  // A ray that stays between two layers must also end.
  const int most_steps = static_cast<int>(6.0 * (range + 2000.0) / step);
  for (int i = 0; i < most_steps && angle * kEarthRadius < range; ++i) {
    push(.5);
    if (spin <= 0.0) break;  // A tilted layer has turned it back.
    const double before = r;
    r += up * step;
    const double turn = spin / (before * r) * step;
    angle += turn;
    push(.5);
    const double height = r - kEarthRadius;
    apex = std::max(apex, height);
    if (height >= kTop) {
      ray.escaped = true;
      save();
      break;
    }
    if (height <= 0.0 && up < 0.0) {
      angle += turn * height / (before - r);  // Back up to the surface
      r = kEarthRadius;
      up = -up;
      save();
      ray.landings.push_back({angle * kEarthRadius, apex});
      apex = 0.0;
      if (ray.landings.size() == kMostLandings) break;
    } else if (!keep_points || i % 4 == 0) {
      save();
    }
  }
  return ray;
}

std::vector<Arrival> Ionosphere::FindArrivals(
    double mhz, std::optional<double>* skip) const {
  constexpr double kAngleStep = .25;
  constexpr size_t kMostHops = 20;
  constexpr double kNear = 15.0;  // km
  std::vector<Arrival> arrivals;
  skip->reset();
  const double range = km_ + 1500.0;
  // Whether two rays belong together: the same layers and not far apart
  const auto together = [](const Ray& a, const Ray& b, size_t hop) {
    for (size_t i = 0; i <= hop; ++i) {
      if (std::fabs(a.landings[i].apex - b.landings[i].apex) > 40.0) {
        return false;
      }
    }
    return std::fabs(a.landings[hop].km - b.landings[hop].km) <
           400.0 * (hop + 1.0);
  };
  Ray last;
  double last_angle = 0.0;
  for (double angle = kLowestAngle; angle < 89.9; angle += kAngleStep) {
    Ray ray = Trace(mhz, angle, range, false, 4.0);
    if (!ray.landings.empty()) {
      const double first = ray.landings[0].km;
      if (!*skip || first < **skip) *skip = first;
    }
    const size_t hops =
        std::min({ray.landings.size(), last.landings.size(), kMostHops});
    for (size_t hop = 0; hop < hops; ++hop) {
      const double from = last.landings[hop].km - km_;
      const double to = ray.landings[hop].km - km_;
      if ((from < 0.0) == (to < 0.0) || !together(last, ray, hop)) continue;
      // Halve the angle until the ray lands at the end.
      double low = last_angle;
      double high = angle;
      double middle = low;
      double miss = 1e9;
      for (int i = 0; i < 12 && std::fabs(miss) > kNear / 5.0; ++i) {
        middle = (low + high) / 2.0;
        const Ray test = Trace(mhz, middle, range, false);
        if (test.landings.size() <= hop) break;
        miss = test.landings[hop].km - km_;
        ((miss < 0.0) == (from < 0.0) ? low : high) = middle;
      }
      if (std::fabs(miss) > kNear) continue;
      Arrival arrival;
      arrival.elevation = middle;
      arrival.ray = Trace(mhz, middle, km_ + 2.0 * kNear, true);
      if (arrival.ray.landings.size() <= hop) continue;
      arrival.name = NameHops(arrival.ray, static_cast<int>(hop) + 1);
      // The rest of the ray, beyond the end, isn't needed.
      const float end = static_cast<float>(arrival.ray.landings[hop].km + .01);
      auto& points = arrival.ray.points;
      while (points.size() > 2 && points.back().km > end) points.pop_back();
      arrival.ray.landings.resize(hop + 1);
      arrivals.push_back(std::move(arrival));
    }
    last = std::move(ray);
    last_angle = angle;
  }
  return arrivals;
}

}  // namespace gui
