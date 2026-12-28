#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "p533.h"

namespace {

// The coefficients of the field
constexpr double kG[7][7] = {
    {0.000000, 0.304112, 0.024035, -0.031518, -0.041794, 0.016256, -0.019523},
    {0.000000, 0.021474, -0.051253, 0.062130, -0.045298, -0.034407, -0.004853},
    {0.000000, 0.000000, -0.013381, -0.024898, -0.021795, -0.019447, 0.003212},
    {0.000000, 0.000000, 0.000000, -.0064960, 0.007008, -0.000608, 0.021413},
    {0.000000, 0.000000, 0.000000, 0.000000, -0.002044, 0.002775, 0.001051},
    {0.000000, 0.000000, 0.000000, 0.000000, 0.000000, 0.000697, 0.000227},
    {0.000000, 0.000000, 0.000000, 0.000000, 0.000000, 0.000000, 0.001115}};

constexpr double kH[7][7] = {
    {0.000000, 0.000000, 0.000000, 0.000000, 0.000000, 0.000000, 0.000000},
    {0.000000, -0.057989, 0.033124, 0.014870, -0.011825, -0.000796, -0.005758},
    {0.000000, 0.000000, -0.001579, -0.004075, 0.010006, -0.002000, -0.008735},
    {0.000000, 0.000000, 0.000000, 0.000210, 0.000430, 0.004597, -0.003406},
    {0.000000, 0.000000, 0.000000, 0.000000, 0.001385, 0.002421, -0.000118},
    {0.000000, 0.000000, 0.000000, 0.000000, 0.000000, -0.001218, -0.001116},
    {0.000000, 0.000000, 0.000000, 0.000000, 0.000000, 0.000000, -0.000325}};

constexpr double kCt[7][7] = {{0.0000000, 0.0000000, 0.33333333, 0.266666666,
                               0.25714286, 0.25396825, 0.25252525},
                              {0.0000000, 0.0000000, 0.00000000, 0.200000000,
                               0.22857142, 0.23809523, 0.24242424},
                              {0.0000000, 0.0000000, 0.00000000, 0.000000000,
                               0.14285714, 0.19047619, 0.21212121},
                              {0.0000000, 0.0000000, 0.00000000, 0.000000000,
                               0.00000000, 0.11111111, 0.16161616},
                              {0.0000000, 0.0000000, 0.00000000, 0.000000000,
                               0.00000000, 0.00000000, 0.09090909},
                              {0.0000000, 0.0000000, 0.00000000, 0.000000000,
                               0.00000000, 0.00000000, 0.00000000},
                              {0.0000000, 0.0000000, 0.00000000, 0.000000000,
                               0.00000000, 0.00000000, 0.00000000}};

// The powers of the ratio between the radius of the Earth and the radius at a
// height
struct Powers {
  explicit Powers(double height) {
    const double ar = kEarthRadius / (kEarthRadius + height);
    for (int n = 1; n <= 6; n++) of[n] = std::pow(ar, (n + 2));
  }
  double of[7] = {};
};

// Finds the dip and the gyrofrequency at `count` heights, and stores them at
// the height indexes hr. The series over the latitude and the longitude are the
// same for all heights.
void FindField(ControlPt* here, const Powers* const powers, const int* hr,
               int count) {
  double p[7][7] = {
      {1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}};

  double dp[7][7] = {
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
      {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}};

  double fx[2] = {};
  double fy[2] = {};
  double fz[2] = {};
  double sumz, sumx, sumy;
  int n, m, i;

  const double sin_lat = std::sin(here->l.lat);
  const double cos_lat = std::cos(here->l.lat);
  double sin_lng[7];
  double cos_lng[7];
  for (m = 0; m <= 6; m++) {
    sin_lng[m] = std::sin(m * here->l.lng);
    cos_lng[m] = std::cos(m * here->l.lng);
  }

  for (n = 1; n <= 6; n++) {
    sumz = 0.0;
    sumx = 0.0;
    sumy = 0.0;

    for (m = 0; m <= n; m++) {
      if (n == m) {
        p[m][n] = cos_lat * p[m - 1][n - 1];
        dp[m][n] = cos_lat * dp[m - 1][n - 1] + sin_lat * p[m - 1][n - 1];
      } else if (n != 1) {
        p[m][n] = sin_lat * p[m][n - 1] - kCt[m][n] * p[m][n - 2];
        dp[m][n] = sin_lat * dp[m][n - 1] - cos_lat * p[m][n - 1] -
                   kCt[m][n] * dp[m][n - 2];
      } else {
        p[m][n] = sin_lat * p[m][n - 1];
        dp[m][n] = sin_lat * dp[m][n - 1] - cos_lat * p[m][n - 1];
      }

      const double wave = kG[m][n] * cos_lng[m] + kH[m][n] * sin_lng[m];
      sumz = sumz + p[m][n] * wave;
      sumx = sumx + dp[m][n] * wave;
      sumy =
          sumy + m * p[m][n] * (kG[m][n] * sin_lng[m] - kH[m][n] * cos_lng[m]);
    }

    for (i = 0; i < count; i++) {
      fz[i] = fz[i] + powers[i].of[n] * (n + 1) * sumz;
      fx[i] = fx[i] - powers[i].of[n] * sumx;
      fy[i] = fy[i] + powers[i].of[n] * sumy;
    }
  }

  for (i = 0; i < count; i++) {
    const double level = std::pow(fx[i], 2) + std::pow((fy[i] / cos_lat), 2);
    here->dip[hr[i]] = std::atan(fz[i] / std::sqrt(level));
    here->fh[hr[i]] = 2.8 * std::sqrt(level + std::pow(fz[i], 2));
  }
}

}  // namespace

// Magfit() calculates the magnetic dip and the gyrofrequency
//   This calculation is described in Section 2 of Rec P.1239 (1997)
//   equations (5) thru (11). This subroutine is patterned after the Fortran
//   subroutine by the same name in the ITS propagation package, 2006.
//   The input lat and long are in radians.
//
//   Initialized the arrays
//   P = The Associated Legendre function
//   DP = The derivative of P
//   CT = Appears to be the Associated Legendre function coefficients as a
//     function of m and n
//   G & H = Numerical coefficients for the field model (gauss)
//
//   INPUT
//     ControlPt *here - Control point of interest
//     double height - Height at which the calculation is made
//
//   OUTPUT
//     here->dip[hr] - Magnetic dip
//     here->fh[hr] - Gyrofrequency
//
//   SUBROUTINES
//     None
//
// For the following input parameters produce the following outputs for the
// Fh, gyrofrequency, and I, magnetic dip angle.
//
// lat_d =   0.732665 radians or (41 + 58/60 + 43/3600) degrees
// long_d =  -1.534227 radians or -(87 + 54/60 + 17/3600) degrees
// height = 1800;
//
// Fh = 0.733686
// I = 1.241669
//
// This routine is based on MAGFIT.FOR in REC533.
void Magfit(ControlPt* here, double height) {
  // dip and fH can only be calculated for 2 heights in this project
  const int hr = height == 300 ? kHr300Km : kHr100Km;
  const Powers powers(height);
  FindField(here, &powers, &hr, 1);
}

void MagfitBothHeights(ControlPt* here) {
  static const Powers kPowers[2] = {Powers(100.0), Powers(300.0)};
  static constexpr int kHr[2] = {kHr100Km, kHr300Km};
  FindField(here, kPowers, kHr, 2);
}
