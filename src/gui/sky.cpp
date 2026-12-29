#include "sky.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "common.h"

namespace gui {
namespace {

constexpr int kMinutes = 24 * 60;  // Of a day

int FloorDivide(int a, int b) { return a / b - (a % b < 0 ? 1 : 0); }

double Wrap(double degrees) {  // To -180 up to 180
  return degrees - 360.0 * std::floor((degrees + 180.0) / 360.0);
}

double Sin(double degrees) { return std::sin(degrees * kDegToRad); }
double Cos(double degrees) { return std::cos(degrees * kDegToRad); }

// Days from noon on 1 January 2000
double SinceJ2000(double days) { return days - 10957.5; }

// The longitudes and the latitude on the ecliptic are from the low-precision
// formulas of the Astronomical Almanac, good to 0.01 degrees for the Sun and
// 0.3 degrees for the Moon.
double SunLongitude(double d) {
  const double g = 357.529 + .98560028 * d;
  return 280.459 + .98564736 * d + 1.915 * Sin(g) + .020 * Sin(2.0 * g);
}

double MoonLongitude(double d) {
  const double t = d / 36525.0;
  return 218.32 + 481267.881 * t + 6.29 * Sin(135.0 + 477198.87 * t) -
         1.27 * Sin(259.3 - 413335.36 * t) + .66 * Sin(235.7 + 890534.22 * t) +
         .21 * Sin(269.9 + 954397.74 * t) - .19 * Sin(357.5 + 35999.05 * t) -
         .11 * Sin(186.5 + 966404.03 * t);
}

double MoonLatitude(double d) {
  const double t = d / 36525.0;
  return 5.13 * Sin(93.3 + 483202.02 * t) + .28 * Sin(228.2 + 960400.89 * t) -
         .28 * Sin(318.3 + 6003.15 * t) - .17 * Sin(217.6 - 407332.21 * t);
}

// The place on Earth below a point of the sky
Place Below(double longitude, double latitude, double d) {
  const double tilt = 23.439 - 3.6e-7 * d;
  const double x = Cos(latitude) * Cos(longitude);
  const double y =
      Cos(latitude) * Sin(longitude) * Cos(tilt) - Sin(latitude) * Sin(tilt);
  const double z =
      Cos(latitude) * Sin(longitude) * Sin(tilt) + Sin(latitude) * Cos(tilt);
  const double turn = 280.46062 + 360.98564737 * d;  // Of the Earth
  return {std::asin(z) * kRadToDeg, Wrap(std::atan2(y, x) * kRadToDeg - turn)};
}

}  // namespace

int ToDays(const Date& date) {
  // Years that start in March have their leap day at the end.
  const int month = date.month + 1;
  const int year = date.year - (month <= 2 ? 1 : 0);
  const int era = FloorDivide(year, 400);
  const int of_era = year - era * 400;
  const int of_year =
      (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + date.day - 1;
  return era * 146097 + of_era * 365 + of_era / 4 - of_era / 100 + of_year -
         719468;
}

Date ToDate(int days) {
  days += 719468;
  const int era = FloorDivide(days, 146097);
  const int of_era = days - era * 146097;
  const int year =
      (of_era - of_era / 1460 + of_era / 36524 - of_era / 146096) / 365;
  const int of_year = of_era - (365 * year + year / 4 - year / 100);
  const int from_march = (5 * of_year + 2) / 153;
  const int month = from_march < 10 ? from_march + 2 : from_march - 10;
  return {year + era * 400 + (month < 2 ? 1 : 0), month,
          of_year - (153 * from_march + 2) / 5 + 1};
}

int DaysInMonth(int year, int month) {
  return ToDays({year + (month == 11 ? 1 : 0), (month + 1) % 12, 1}) -
         ToDays({year, month, 1});
}

int Weekday(int days) { return days + 3 - 7 * FloorDivide(days + 3, 7); }

int DayOf(int time) { return FloorDivide(time, kMinutes); }

int MinuteOf(int time) { return time - DayOf(time) * kMinutes; }

int CurrentTime() {
  return static_cast<int>(
      std::chrono::duration_cast<std::chrono::minutes>(
          std::chrono::system_clock::now().time_since_epoch())
          .count());
}

int LocalOffset(int time) {
  std::time_t seconds = static_cast<std::time_t>(time) * 60;
  // Windows has no local time before 1970. The calendar repeats after 400
  // years.
  if (time < kMinutes) seconds += static_cast<std::time_t>(146097) * 86400;
  std::tm local = {};
#if defined(_WIN32)
  if (localtime_s(&local, &seconds) != 0) return 0;
#else
  if (localtime_r(&seconds, &local) == nullptr) return 0;
#endif
  const std::time_t shown =
      (static_cast<std::time_t>(
           ToDays({local.tm_year + 1900, local.tm_mon, local.tm_mday})) *
           kMinutes +
       local.tm_hour * 60 + local.tm_min) *
      60;
  return static_cast<int>((shown - seconds) / 60);
}

const char* MonthName(int month) {
  constexpr const char* kMonths[] = {
      "January", "February", "March",     "April",   "May",      "June",
      "July",    "August",   "September", "October", "November", "December"};
  return kMonths[month];
}

std::string FormatDate(int days) {
  const Date date = ToDate(days);
  char text[32];
  std::snprintf(text, sizeof(text), "%d %.3s %d", date.day,
                MonthName(date.month), date.year);
  return text;
}

std::string FormatMinute(int minute) {
  char text[32];
  std::snprintf(text, sizeof(text), "%02d:%02d", minute / 60, minute % 60);
  return text;
}

std::string FormatOffset(int minutes) {
  if (minutes == 0) return "UTC";
  const int size = std::abs(minutes);
  char text[32];
  if (size % 60 == 0) {
    std::snprintf(text, sizeof(text), "UTC%+d", minutes / 60);
  } else {
    std::snprintf(text, sizeof(text), "UTC%c%d:%02d", minutes < 0 ? '-' : '+',
                  size / 60, size % 60);
  }
  return text;
}

std::optional<int> ParseTime(const std::string& text) {
  int hour = 0;
  int minute = 0;
  if (text.find(':') != std::string::npos) {
    if (std::sscanf(text.c_str(), "%d:%d", &hour, &minute) != 2) return {};
  } else {
    if (std::sscanf(text.c_str(), "%d", &hour) != 1) return {};
    if (hour > 24) {
      minute = hour % 100;
      hour /= 100;
    }
  }
  const int result = hour * 60 + minute;
  if (hour < 0 || minute < 0 || minute > 59 || result > kMinutes) return {};
  return result;
}

Place SunPlace(double days) {
  const double d = SinceJ2000(days);
  return Below(SunLongitude(d), 0.0, d);
}

Place MoonPlace(double days) {
  const double d = SinceJ2000(days);
  return Below(MoonLongitude(d), MoonLatitude(d), d);
}

double MoonPhase(double days) {
  const double d = SinceJ2000(days);
  const double phase = Wrap(MoonLongitude(d) - SunLongitude(d));
  return phase < 0.0 ? phase + 360.0 : phase;
}

const char* MoonPhaseName(double phase) {
  constexpr const char* kNames[] = {
      "New Moon",  "Waxing crescent", "First quarter", "Waxing gibbous",
      "Full Moon", "Waning gibbous",  "Last quarter",  "Waning crescent"};
  // The four main phases last about a day, which is 12 degrees.
  const int quarter = static_cast<int>(std::lround(phase / 90.0));
  if (std::fabs(phase - quarter * 90.0) <= 6.0) return kNames[quarter % 4 * 2];
  return kNames[static_cast<int>(phase / 90.0) % 4 * 2 + 1];
}

double MoonLight(double phase) { return (1.0 - Cos(phase)) / 2.0; }

}  // namespace gui
