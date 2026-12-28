#include "antennas.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <fstream>
#include <functional>
#include <sstream>
#include <utility>

#include "common.h"

namespace gui {
namespace {

using Complex = std::complex<double>;

constexpr double kRadialLoss = 5.0;  // Loss of the radials of a vertical, ohms
constexpr double kLightSpeed = 299.792458;  // Metres times MHz
constexpr double kNoGain = -99.99;          // dBi
constexpr double kYagiFrom = 14.0;          // MHz; a dipole replaces it below
constexpr Complex kI(0.0, 1.0);

// The horizontal and vertical reflection coefficients of the ground.
std::pair<Complex, Complex> Fresnel(Complex cos_z, Complex eps) {
  const Complex root = std::sqrt(eps - 1.0 + cos_z * cos_z);
  return {(cos_z - root) / (cos_z + root),
          (eps * cos_z - root) / (eps * cos_z + root)};
}

// Returns the complex permittivity of the ground.
Complex ComplexPermittivity(const Ground& ground, double mhz) {
  return {ground.permittivity,
          -60.0 * (kLightSpeed / mhz) * ground.conductivity / 1000.0};
}

double ToDb(double power) {
  return power <= 1e-10 ? kNoGain : std::max(kNoGain, 10 * std::log10(power));
}

// Returns the input power of a dipole over its free-space power, for the same
// current. `kh` is the height times the wave number.
double PowerRatio(double kh, Complex eps) {
  constexpr int kSteps = 4000;
  double propagating = 0.0;
  for (int i = 0; i < kSteps; ++i) {
    const double cos_z = (i + .5) / kSteps;
    const auto [rs, rp] = Fresnel(cos_z, eps);
    propagating +=
        ((rs - cos_z * cos_z * rp) * std::exp(-2.0 * kI * kh * cos_z)).real();
  }
  // The evanescent part, where the cosine is imaginary: cos_z = -j t.
  constexpr int kEvanescentSteps = 20000;
  const double t_max = 12.0 / kh;
  double evanescent = 0.0;
  for (int i = 0; i < kEvanescentSteps; ++i) {
    const double t = (i + .5) * t_max / kEvanescentSteps;
    const Complex cos_z = -kI * t;
    const auto [rs, rp] = Fresnel(cos_z, eps);
    evanescent +=
        (kI * (rs - cos_z * cos_z * rp) * std::exp(-2.0 * kh * t)).real();
  }
  return 1.0 +
         .75 * (propagating / kSteps + evanescent * t_max / kEvanescentSteps);
}

// The pattern of horizontal half-wave elements. `scale` is the power gain of
// one element in free space. `array` gives the relative power towards a
// direction from the component of that direction along the boom.
void FillHorizontal(double mhz, double height, Complex eps, double scale,
                    const std::function<double(double)>& array,
                    GainTable* table) {
  const double kh = 2.0 * kPi * height * mhz / kLightSpeed;
  for (int az = 0; az < GainTable::kAzimuths; ++az) {
    std::fill_n(table->Row(az), GainTable::kElevations, kNoGain);
  }
  for (int el = 1; el < GainTable::kElevations; ++el) {
    const double sin_el = std::sin(el * kDegToRad);
    const double cos_el = std::cos(el * kDegToRad);
    const auto [rs, rp] = Fresnel(sin_el, eps);
    const Complex phase = std::exp(-2.0 * kI * kh * sin_el);
    const double horizontal = std::norm(1.0 + rs * phase);
    const double vertical = std::norm(1.0 - rp * phase);
    for (int az = 0; az < GainTable::kAzimuths; ++az) {
      const double sin_az = std::sin(az * kDegToRad);
      const double cos_az = std::cos(az * kDegToRad);
      const double along = cos_el * sin_az;
      const double sin2 = 1.0 - along * along;
      if (sin2 < 1e-9) continue;
      const double element = std::cos(kPi / 2.0 * along);
      const double ground = cos_az * cos_az * horizontal +
                            sin_az * sin_az * sin_el * sin_el * vertical;
      table->Row(az)[el] = ToDb(scale * element * element / (sin2 * sin2) *
                                ground * array(cos_el * cos_az));
    }
  }
}

// Returns Si(x) and Ci(x).
std::pair<double, double> SinCosIntegral(double x) {
  double si = 0.0;
  double ci = 0.5772156649 + std::log(x);
  double term = 1.0;
  for (int n = 1; n < 80; ++n) {
    term *= x / n;
    const double sign = n / 2 % 2 ? -1.0 : 1.0;
    (n % 2 ? si : ci) += sign * term / n;
  }
  return {si, ci};
}

// The mutual impedance of parallel half-wave dipoles, for a distance in
// wavelengths.
Complex MutualImpedance(double distance) {
  const double k = 2.0 * kPi;
  const double r = std::hypot(distance, .5);
  const auto [s0, c0] = SinCosIntegral(k * distance);
  const auto [s1, c1] = SinCosIntegral(k * (r + .5));
  const auto [s2, c2] = SinCosIntegral(k * (r - .5));
  return {30.0 * (2.0 * c0 - c1 - c2), -30.0 * (2.0 * s0 - s1 - s2)};
}

// The array factor of a reflector, driven element and director.
std::function<double(double)> YagiArray() {
  constexpr std::array<double, 3> kPositions = {-.15, 0.0, .15};  // Wavelengths
  constexpr std::array<double, 3> kReactances = {40.0, 0.0, -40.0};  // Ohms
  Complex rows[3][4];
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      rows[i][j] =
          i == j ? Complex(73.1, kReactances[i])
                 : MutualImpedance(std::fabs(kPositions[i] - kPositions[j]));
    }
    rows[i][3] = i == 1 ? 1.0 : 0.0;  // Only the driven element is fed.
  }
  for (int i = 0; i < 3; ++i) {
    for (int r = 0; r < 3; ++r) {
      if (r == i) continue;
      const Complex factor = rows[r][i] / rows[i][i];
      for (int c = 0; c < 4; ++c) rows[r][c] -= factor * rows[i][c];
    }
  }
  std::array<Complex, 3> currents;
  for (int i = 0; i < 3; ++i) currents[i] = rows[i][3] / rows[i][i];
  return [=](double x) {
    Complex field = 0.0;
    for (int i = 0; i < 3; ++i) {
      field += currents[i] * std::exp(2.0 * kPi * kI * kPositions[i] * x);
    }
    return 120.0 / currents[1].real() * std::norm(field);
  };
}

void FillVertical(Complex eps, GainTable* table) {
  constexpr int kSteps = 400;
  double* row = table->Row(0);
  row[0] = kNoGain;
  for (int el = 1; el < GainTable::kElevations; ++el) {
    const double sin_el = std::sin(el * kDegToRad);
    const double cos_el = std::cos(el * kDegToRad);
    Complex field = 0.0;
    for (int i = 0; i < kSteps; ++i) {
      const double u = (i + .5) * kPi / 2.0 / kSteps;
      field += std::cos(u) * std::exp(kI * u * sin_el);
    }
    field *= kPi / 2.0 / kSteps;
    const Complex rp = Fresnel(sin_el, eps).second;
    const double scale = 376.73 / (4.0 * kPi * (36.6 + kRadialLoss));
    row[el] = ToDb(scale * cos_el * cos_el *
                   std::norm(field + rp * std::conj(field)));
  }
  for (int az = 1; az < GainTable::kAzimuths; ++az) {
    std::copy_n(row, GainTable::kElevations, table->Row(az));
  }
}

bool ReadType13File(const std::string& path, GainTable* table) {
  std::ifstream file(path);
  std::string line;
  int number = 0;
  while (number < 6 && std::getline(file, line)) {
    if (line.find_first_not_of(" \t\r") != std::string::npos) ++number;
  }
  // The maximum gain is on the third line, but the gains include it when it is
  // 0, as in all the files that this project writes.
  for (int az = 0; az < GainTable::kAzimuths; ++az) {
    for (int el = 0; el < GainTable::kElevations; el += 10) {
      if (!std::getline(file, line) || line.size() < 10) return false;
      std::istringstream values(line.substr(9));
      for (int i = el; i < std::min(el + 10, GainTable::kElevations); ++i) {
        if (!(values >> table->Row(az)[i])) return false;
      }
    }
  }
  return true;
}

}  // namespace

bool IsDirectional(AntennaKind kind) {
  return kind != AntennaKind::kVertical && kind != AntennaKind::kIsotropic;
}

bool NeedsGround(AntennaKind kind) {
  return kind != AntennaKind::kIsotropic && kind != AntennaKind::kFile;
}

std::shared_ptr<const GainTable> MakeGainTable(const AntennaChoice& choice,
                                               double mhz) {
  auto table = std::make_shared<GainTable>();
  const double height = std::max(1.0, choice.height);
  const Complex eps = ComplexPermittivity(choice.ground, mhz);
  AntennaKind kind = choice.kind;
  if (kind == AntennaKind::kYagi && mhz < kYagiFrom) {
    kind = AntennaKind::kDipole;
  }
  switch (kind) {
    case AntennaKind::kDipole: {
      const double kh = 2.0 * kPi * height * mhz / kLightSpeed;
      const double ratio = PowerRatio(kh, eps);
      FillHorizontal(
          mhz, height, eps, 1.6409 / ratio, [](double) { return 1.0; },
          table.get());
      break;
    }
    case AntennaKind::kYagi:
      FillHorizontal(mhz, height, eps, 1.0, YagiArray(), table.get());
      break;
    case AntennaKind::kVertical:
      FillVertical(eps, table.get());
      break;
    case AntennaKind::kIsotropic:
      break;
    case AntennaKind::kFile:
      if (!ReadType13File(choice.file, table.get())) return nullptr;
      break;
  }
  return table;
}

void TurnedAntenna::Turn(const GainTable& table, double bearing,
                         Antenna* antenna) {
  const int turn = static_cast<int>(std::lround(bearing));
  for (int az = 0; az < GainTable::kAzimuths; ++az) {
    const int from = ((az - turn) % 360 + 360) % 360;
    // P533 only reads the pattern.
    rows_[az] = const_cast<double*>(table.Row(from));
  }
  table_ = rows_.data();
  antenna->freqn = 1;
  antenna->freqs = &frequency_;
  antenna->pattern = &table_;
}

}  // namespace gui
