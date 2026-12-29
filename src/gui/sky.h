#ifndef ITURHFPROP_GUI_SKY_H_
#define ITURHFPROP_GUI_SKY_H_

#include <optional>
#include <string>

#include "place.h"

namespace gui {

// Days are counted from 1 January 1970, and times in minutes from its start,
// UTC. Both can be negative.
struct Date {
  int year;
  int month;  // 0 is January
  int day;    // From 1
};
int ToDays(const Date& date);
Date ToDate(int days);
int DaysInMonth(int year, int month);
int Weekday(int days);  // 0 is Monday
int DayOf(int time);    // The day of a time in minutes
int MinuteOf(int time);
int CurrentTime();
// The local time of this computer minus UTC, in minutes, at a time
int LocalOffset(int time);

std::string FormatDate(int days);       // For example, 5 Jan 2027
std::string FormatOffset(int minutes);  // For example, UTC+1
std::string FormatMinute(int minute);   // For example, 18:30
// Reads 18:30, 1830 or 18, up to 24:00, as a minute of the day.
std::optional<int> ParseTime(const std::string& text);
const char* MonthName(int month);  // For example, January

// The places where the Sun and the Moon are overhead. `days` is the time in
// days from the start of 1970, UTC.
Place SunPlace(double days);
Place MoonPlace(double days);

// How far the Moon is ahead of the Sun, in degrees: 0 is new, 90 the first
// quarter, 180 full and 270 the last quarter.
double MoonPhase(double days);
const char* MoonPhaseName(double phase);
double MoonLight(double phase);  // The part that is lit, from 0 to 1

}  // namespace gui

#endif  // ITURHFPROP_GUI_SKY_H_
