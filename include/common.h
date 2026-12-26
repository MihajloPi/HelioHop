#ifndef ITURHFPROP_COMMON_H_
#define ITURHFPROP_COMMON_H_

#include <cfloat>
#include <type_traits>

// The smaller and larger of two numbers. Unlike Min() and Max() these
// return y if either is not a number, which the calculations rely on, and
// accept two different types.
template <typename X, typename Y>
constexpr std::common_type_t<X, Y> Min(X x, Y y) {
  return x < y ? x : y;
}
template <typename X, typename Y>
constexpr std::common_type_t<X, Y> Max(X x, Y y) {
  return x > y ? x : y;
}

// Define some constants to enhance readability
inline constexpr double kPi = 3.14159265358979323846;
// International Union of Geodesy and Geophysics mean Earth radius.
inline constexpr double kEarthRadius = 6371.009;      // km
inline constexpr double kDegToRad = 0.0174532925;     // PI/180
inline constexpr double kRadToDeg = 57.2957795;       // 180/PI
inline constexpr double kSpeedOfLight = 299792458.0;  // Velocity of light (m/s)

// Numbers used as indicators
inline constexpr int kTinyDb = DBL_MIN_10_EXP;  // Smallest number in dB
inline constexpr double kTooBig = DBL_MAX;  // Large number typically an error

//////////////////////////////////////////////////////////////////////////////
//      Copyright  International Telecommunication Union (ITU) 2018         //
//                     All rights reserved.                                 //
// No part of this publication may be reproduced, by any means whatsoever,  //
//              without written permission of ITU                           //
//////////////////////////////////////////////////////////////////////////////
#endif  // ITURHFPROP_COMMON_H_
