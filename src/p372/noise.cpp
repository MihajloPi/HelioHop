#include "noise.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>

#include "common.h"

static void GalacticNoise(NoiseParams* noise_p, double frequency);
static void ManMadeNoise(NoiseParams* noise_p, double frequency);
static void GetFamParameters(NoiseParams* noise_p, FamStats* fs, double lng,
                             double lat, double frequency);

// Determines atmospheric, man-made and galactic noise and the associated
// decile values.
// The routine AtmosphericNoise() is the most involved calculation.
// The other two routines (GalacticNoise() and ManMadeNoise()) were
// written for consistancy.
// The Noise() routine also determines the combined noise.
//
// INPUT
//   NoiseParams *noise_p
//   double manMadeNoise
//   int hour
//   double rlng (rad)
//   double rlat (rad)
//   double frequency
//
// OUTPUT
//   noise_p->dl_t - Upper decile total noise
//   noise_p->fam_t - Total noise
//   noise_p->du_t - Lower decile total noise
//
//   via AtmosphericNoise()
//   noise_p->fa_a - Atmospheric noise
//   noise_p->du_a - Upper decile deviation of atmospheric noise
//   noise_p->dl_a - Lower decile deviation of atmospheric noise
//
//   via GalacticNoise()
//   noise_p->fa_g - Galactic noise
//   noise_p->du_g - Upper decile deviation of galactic noise
//   noise_p->dl_g - Lower decile deviation of galactic noise
//
//   via ManMadeNoise()
//   noise_p->fa_m - Man-made noise
//   noise_p->du_m - Upper decile deviation of man-made noise
//   noise_p->dl_m - Lower decile deviation of man-made noise
//
// SUBROUTINES
//   AtmosphericNoise()
//   GalacticNoise()
//   ManMadeNoise()
//
//   These software methods for the prediction of the performance of HF
//   circuits based on Recommendations ITU-R P.533-14 and P.372-13.
//   The ITURHFProp, P533 and P372 software has been developed
//   collaboratively by participants in ITU-R Study Group 3.
//   It may be used by implementers in their implementation of the
//   Recommendation as well as in revisions of the specific original
//   Recommendation and in other ITU Recommendations, free from any
//   copyright assertions.
//
//   This software is provided "as is" WITH NO WARRANTIES,
//   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO, THE WARRANTIES OF
//   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
//   NON-INFRINGEMENT OF INTELLECTUAL PROPERTY RIGHTS.
//
//   The ITU shall not be held liable in any event for any damages
//   whatsoever (including, without limitation, damages for loss of
//   profits, business interruption, loss of information, or any other
//   pecuniary loss) arising out of or related to use of the software.
int Noise(NoiseParams* noise_p, int hour, double rlng, double rlat,
          double frequency) {
  double sigma_a;  // Standard deviation of the atmospheric noise
  double sigma_g;  // Standard deviation of the galactic noise
  double sigma_m;  // Standard deviation of the man-made noise
  double c;        // Constant for the calculation of the combined noise
  double alpha_t;
  double beta_t;
  double gamma_t;
  double sigma_t;
  double fam_tu, fam_tl;

  // ******************************************************************* //
  // **************** Noise Calulation Override ************************ //
  // ******************************************************************* //
  if (noise_p->man_made_noise < 0.0) {
    // If the manMadeNoise is negative, the user wants to override the
    // noise calculation. There are no decile values or noise components.
    // Although they should already be initialized, set all of the statistical
    // noise components to 0.0 to make it clear that you are canceling the
    // noise calculation.
    // Then, set the total noise to the desired values and return.

    noise_p->du_a = 0.0;
    noise_p->du_g = 0.0;
    noise_p->du_m = 0.0;

    noise_p->dl_a = 0.0;
    noise_p->dl_g = 0.0;
    noise_p->dl_m = 0.0;

    noise_p->fa_a = 0.0;
    noise_p->fa_g = 0.0;
    noise_p->fa_m = noise_p->man_made_noise;

    noise_p->du_t = 0.0;
    noise_p->dl_t = 0.0;

    noise_p->fam_t = -noise_p->man_made_noise;

    return kRtnNoiseOk;
  }
  // ********************************************************************* //
  // **************** End Noise Calulation Override ********************** //
  // ********************************************************************* //

  AtmosphericNoise(noise_p, hour, rlng, rlat, frequency);

  GalacticNoise(noise_p, frequency);

  ManMadeNoise(noise_p, frequency);

  // Determine the combined noise according to ITU-R P.372-10 Section 8
  // "The Combination of Noises from Several Sources".
  // Find the upper decile sigmaT.
  sigma_a = noise_p->du_a / 1.282;
  sigma_g = 1.56;
  sigma_m = noise_p->du_m / 1.282;

  c = 10.0 / std::log(10.0);

  alpha_t = std::exp((noise_p->fa_a / c) +
                     (std::pow(sigma_a, 2) / (2.0 * std::pow(c, 2)))) +
            std::exp((noise_p->fa_g / c) +
                     (std::pow(sigma_g, 2) / (2.0 * std::pow(c, 2)))) +
            std::exp((noise_p->fa_m / c) +
                     (std::pow(sigma_m, 2) / (2.0 * std::pow(c, 2))));

  beta_t = std::pow(std::exp((noise_p->fa_a / c) +
                             (std::pow(sigma_a, 2) / (2.0 * std::pow(c, 2)))),
                    2) *
               (std::exp(std::pow(sigma_a / c, 2)) - 1.0) +
           std::pow(std::exp((noise_p->fa_g / c) +
                             (std::pow(sigma_g, 2) / (2.0 * std::pow(c, 2)))),
                    2) *
               (std::exp(std::pow(sigma_g / c, 2)) - 1.0) +
           std::pow(std::exp((noise_p->fa_m / c) +
                             (std::pow(sigma_m, 2) / (2.0 * std::pow(c, 2)))),
                    2) *
               (std::exp(std::pow(sigma_m / c, 2)) - 1.0);

  gamma_t = std::exp(noise_p->fa_a / c) + std::exp(noise_p->fa_g / c) +
            std::exp(noise_p->fa_m / c);

  if ((noise_p->du_a > 12.0) || (noise_p->du_g > 12.0) ||
      (noise_p->du_m > 12.0)) {
    sigma_t = c * std::sqrt(2.0 * std::log(alpha_t / gamma_t));
  } else {
    sigma_t = c * std::sqrt(std::log(1.0 + (beta_t / std::pow(alpha_t, 2))));
  }

  fam_tu =
      c * (std::log(alpha_t) - (std::pow(sigma_t, 2) / (2.0 * std::pow(c, 2))));

  noise_p->du_t = 1.282 * sigma_t;

  // Find the lower decile sigmaT.
  sigma_a = noise_p->dl_a / 1.282;
  sigma_g = 1.56;
  sigma_m = noise_p->dl_m / 1.282;

  c = 10.0 / std::log(10.0);

  alpha_t = std::exp((noise_p->fa_a / c) +
                     (std::pow(sigma_a, 2) / (2.0 * std::pow(c, 2)))) +
            std::exp((noise_p->fa_g / c) +
                     (std::pow(sigma_g, 2) / (2.0 * std::pow(c, 2)))) +
            std::exp((noise_p->fa_m / c) +
                     (std::pow(sigma_m, 2) / (2.0 * std::pow(c, 2))));

  beta_t = std::pow(std::exp((noise_p->fa_a / c) +
                             (std::pow(sigma_a, 2) / (2.0 * std::pow(c, 2)))),
                    2) *
               (std::exp(std::pow(sigma_a / c, 2)) - 1.0) +
           std::pow(std::exp((noise_p->fa_g / c) +
                             (std::pow(sigma_g, 2) / (2.0 * std::pow(c, 2)))),
                    2) *
               (std::exp(std::pow(sigma_g / c, 2)) - 1.0) +
           std::pow(std::exp((noise_p->fa_m / c) +
                             (std::pow(sigma_m, 2) / (2.0 * std::pow(c, 2)))),
                    2) *
               (std::exp(std::pow(sigma_m / c, 2)) - 1.0);

  gamma_t = std::exp(noise_p->fa_a / c) + std::exp(noise_p->fa_g / c) +
            std::exp(noise_p->fa_m / c);

  if ((noise_p->dl_a > 12.0) || (noise_p->dl_g > 12.0) ||
      (noise_p->dl_m > 12.0)) {
    sigma_t = c * std::sqrt(2.0 * std::log(alpha_t / gamma_t));
  } else {
    sigma_t = c * std::sqrt(std::log(1.0 + (beta_t / std::pow(alpha_t, 2))));
  }

  fam_tl =
      c * (std::log(alpha_t) - (std::pow(sigma_t, 2) / (2.0 * std::pow(c, 2))));

  noise_p->dl_t = 1.282 * sigma_t;

  noise_p->fam_t = Min(fam_tu, fam_tl);  // Worst-case noise.

  return kRtnNoiseOk;
}

// This method is based on REC533() code and not an ITU Recommendation.
// Although it does provide the numbers that are required.
// Specifically, the statistics of Fam described in ITU-R P.372-10
// Section 4 Figs. 15c to 38c.
//
// The calculation of the atmospheric noise is based on using one or two
// four hour time blocks to determine the noise. The following code sets the
// two
// counters FS_now.tmblk and FS_adj.tmblk to the correct 4 hour time block,
// See P.372-9 for the six 4hr time blocks graph sets.
// The time blocks are determined by first choosing the timeblock that
// contains LMT of the reciever, lrxmt.
// The time block, FS_now.tmblk, is set to the index of the timeblock that
// contains lrxmt. The "adjacent" time block, FS_adj.tmblk is then
// determined in the following way.
// If lrsmt occurs in the first 2 hours of the FS_now.tmblk'th time block,
// then FS_adj.tmblk is set to the timeblock previous to FS_now.tmblk.
// If lrxmt occurs in the 3rd hour of the FS_now.tmblk'th time block, then
// FS_adj.tmblk is set to FS_now.tmblk, i.e., FS_now.tmblk = FS_adj.tmblk.
// If lrxmt occurs in the 4th hour of the time block, then FS_adj.tmblk is
// set to the next timeblock.
//   tmblk = time block of interest
//   tmblk     Reciever LMT hours
//    0           0000-0400
//    1           0400-0800
//    2           0800-1200
//    3           1200-1600
//    4           1600-2000
//    5           2000-2400
//
// This routine is based on portions of the REC533() routines:
// GENFAM(), GENOIS1(), ANOIS1() and NOISY().
//
// INPUT
//   NoiseParams *noise_p
//   int hour
//   double lng (rad)
//   double lat (rad)
//   double frequency
//
// OUTPUT
//   noise_p->fa_a - Atmospheric noise
//   noise_p->du_a - Upper decile deviation of atmospheric noise
//   noise_p->dl_a - Lower decile deviation of atmospheric noise
//
// SUBROUTINES
//   GetFamParameters()
void AtmosphericNoise(NoiseParams* noise_p, int hour, double rlng, double rlat,
                      double frequency) {
  int lrxmt;   // Local reciever mean time
  double slp;  // Interpolation factor
  double fa;   // Linear noise power above kTB in 1 MHz

  FamStats fs_now;
  FamStats fs_adj;

  // Find the local time (0-23) from the clock UTC, hour, and the longitude.
  lrxmt = hour + static_cast<int>(rlng / (15.0 * kDegToRad));

  // Roll over the local time if necessary.
  if (lrxmt < 0) {
    lrxmt += 24;
  } else if (lrxmt > 23) {
    lrxmt -= 24;
  }

  // The atmospheric noise is determined by:
  //   i) finding the atmospheric noise at the current time block at the
  //    reciever local mean time.
  //   ii) finding the noise for the "adjacent" time block and
  //   iii) iterating between the two noise values.
  // There are 6 time blocks so the modulo 6 keeps the indexes inbounds.
  fs_now.tmblk = (lrxmt / 4) % 6;
  fs_adj.tmblk = (fs_now.tmblk + 1) % 6;

  GetFamParameters(noise_p, &fs_now, rlng, rlat, frequency);
  GetFamParameters(noise_p, &fs_adj, rlng, rlat, frequency);

  // Interpolate is based on the local reciever mean time, lrxmt,
  // and the 4 hour timeblock.
  slp = std::fmod(lrxmt, 4.0) / 4.0;

  fa = std::pow(10.0, (fs_now.fa / 10.0)) +
       (std::pow(10.0, (fs_adj.fa / 10.0)) -
        std::pow(10.0, (fs_now.fa / 10.0))) *
           slp;
  noise_p->fa_a = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.du / 10.0)) +
       (std::pow(10.0, (fs_adj.du / 10.0)) -
        std::pow(10.0, (fs_now.du / 10.0))) *
           slp;
  noise_p->du_a = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.dl / 10.0)) +
       (std::pow(10.0, (fs_adj.dl / 10.0)) -
        std::pow(10.0, (fs_now.dl / 10.0))) *
           slp;
  noise_p->dl_a = 10.0 * std::log10(fa);

  return;
}

// Find the atmospheric noise parameters given in Figs. 15c to 38c in
// P.372-10.
// This routine is based on portions of the REC533() routines:
// GENFAM(), GENOIS1(), ANOIS1() and NOISY().
//
//   INPUT
//     NoiseParams *noise_p
//     FamStats *FS
//     double lng
//     double lat
//     double frequency
//
//  OUTPUT
//    FamStats *FS - structure containing the noise parameters
//
//  SUBROUTINES
//    None
static void GetFamParameters(NoiseParams* noise_p, FamStats* fs, double lng,
                             double lat, double frequency) {
  double v[5];
  double u[2];
  double cz = 0.0;
  double pz;
  double px;
  double x;
  double y;
  double fam_1mhz;  // Atmospheric noise Fam (dB above kT0b at 1 MHz)
  double r;
  double zz[30];  // This assumes lm = 29
  double q;       // Temp Latitude or Longitude

  int i, j, k;
  int lm, ln;

  // First find the atmospheric noise Fam (dB above kT0b at 1 MHz).
  // Set the limits of the Fourier series
  lm = 29;
  ln = 15;
  // The longitude used here is the geographic east longitude
  // (0 to 2*PI radians).
  // Initialize the temp, q, as half the geographic east longitude.
  if (lng < 0.0) {
    q = (lng + 2.0 * kPi) / 2.0;
  } else {
    q = lng / 2.0;
  }

  // Calculate the longitude series
  double wave[15];  // This assumes ln = 15
  for (k = 0; k < ln; k++) wave[k] = std::sin((k + 1.0) * q);
  for (j = 0; j < lm; j++) {
    zz[j] = 0.0;  // Initialize ZZ[j]
    r = 0.0;
    for (k = 0; k < ln; k++) {
      r = r + wave[k] * noise_p->fakp[fs->tmblk][k][j];
    }
    zz[j] = r + noise_p->fakp[fs->tmblk][15][j];
  }

  // Calculate the latitude series
  // Reuse the temp, q, as the latitude plus 90 degrees
  q = (lat + kPi / 2.0);

  r = 0.0;
  for (j = 0; j < lm; j++) {
    r = r + std::sin((j + 1.0) * q) * zz[j];
  }
  // Final Fourier series calculation.
  // (Note the linear nomalization using fakabp values)
  fam_1mhz =
      r + noise_p->fakabp[fs->tmblk][0] + noise_p->fakabp[fs->tmblk][1] * q;

  // Determine if the reciever latitude is positive or negative
  if (lat < 0) {
    i = fs->tmblk + 6;  // TIMEBLOCKINDX=TIMEBLOCKINDX+6
  } else {
    i = fs->tmblk;  // TIMEBLOCKINDX=TIMEBLOCKINDX
  }

  // for k = 0 then U1 = -0.75
  // for k = 1 then U1 = U
  u[0] = -0.75;
  // U = (8. * 2.**X - 11.)/4. where X = ALOG10(FREQ)
  u[1] = (8.0 * std::pow(2.0, std::log10(frequency)) - 11.0) / 4.0;
  // Please See Page 5 NBS Tech Note 318 Lucas and Harper
  // "A Numerical Representation of CCIR Report 322 High Frequeny (3-30 Mc/s)
  // Atmospheric Radio Noise Data".
  for (k = 0; k < 2; k++) {
    // PZ = U1*FAM(1,TIMEBLOCKINDX) + FAM(2,TIMEBLOCKINDX)
    pz = u[k] * noise_p->fam[i][0] + noise_p->fam[i][1];
    // PX = U1*FAM(8,TIMEBLOCKINDX) + FAM(9,TIMEBLOCKINDX)
    px = u[k] * noise_p->fam[i][7] + noise_p->fam[i][8];

    for (j = 2; j < 7; j++) {
      // PZ = U1*PZ + FAM(I,TIMEBLOCKINDX)
      pz = u[k] * pz + noise_p->fam[i][j];
      // PX = U1*PX + FAM(I+7,TIMEBLOCKINDX)
      px = u[k] * px + noise_p->fam[i][j + 7];
    }  // j=2,6

    if (k == 0) {
      cz = fam_1mhz * (2.0 - pz) - px;
      // U1 = U
    }
  }  // k=0,1

  // Frequency variation of atmospheric noise
  fs->fa = cz * pz + px;

  // Limit frequency to 20 MHz for Du, Dl, SigmaDu, SigmaDl
  // because curves in ITU-R P.372 only go to 20 MHz.
  x = std::log10(frequency);
  if (frequency > 20.0) {
    x = std::log10(20.0);
  }

  for (j = 0; j < 5; j++) {  // DO I=1,5
    // Limit frequency to 10 MHz for SigmaFam
    // because curves in ITU-R P.372 only go to 10 MHz.
    // IF((I .EQ. 5) .AND. (FREQ .GT. 10.0)) THEN
    if ((j == 4) && (frequency > 10.0)) {
      x = 1.0;
    }
    // Y = DUD(1,TIMEBLOCKINDX,I)
    y = noise_p->dud[j][i][0];

    for (k = 1; k < 5; k++) {
      // Y = Y*X + DUD(J,TIMEBLOCKINDX,I)
      y = y * x + noise_p->dud[j][i][k];
    }  // k=1,4

    v[j] = y;  // V(I) = Y
  }  // j=0,4

  // Store the return values
  fs->du = v[0];         // Du = V(1)
  fs->dl = v[1];         // Dl = V(2)
  fs->sigma_du = v[2];   // Sigma_Du = V(3)
  fs->sigma_dl = v[3];   // Sigma_Dl = V(4)
  fs->sigma_fam = v[4];  // Sigma_Fam = V(5)

  return;
}

// Determine the man-made noise in accordance with Section 5
// "Man-made noise" P.372-10.
//
//   INPUT
//     NoiseParams *noise_p
//     double manMadeNoise
//     double frequency
//
//   OUTPUT
//     noise_p->fa_m - Man-made noise
//     noise_p->du_m - Upper decile deviation of man-made noise
//     noise_p->dl_m - Lower decile deviation of man-made noise
//
//   SUBROUTINES
//     None
static void ManMadeNoise(NoiseParams* noise_p, double frequency) {
  double c, d;  // Intermediate values for the calculation of FaM

  if (noise_p->man_made_noise == kCity) {
    c = 76.8;
    d = 27.7;
    // Use the CITY category in Table 2 P.372-10 for the deciles
    noise_p->du_m = 11.0;
    noise_p->dl_m = 6.7;
  } else if (noise_p->man_made_noise == kResidential) {
    c = 72.5;
    d = 27.7;
    // Use the RESIDENTIAL category in Table 2 P.372-10 for the deciles
    noise_p->du_m = 10.6;
    noise_p->dl_m = 5.3;
  } else if (noise_p->man_made_noise == kRural) {
    c = 67.2;
    d = 27.7;
    // Use the RURAL category in Table 2 P.372-10 for the deciles
    noise_p->du_m = 9.2;
    noise_p->dl_m = 4.6;
  } else if (noise_p->man_made_noise == kQuietRural) {
    c = 53.6;
    d = 28.6;
    // Use the RURAL category in Table 2 P.372-10 for the deciles
    noise_p->du_m = 9.2;
    noise_p->dl_m = 4.6;
  }
  // The noise categories QUIET and NOISY are not in ITU-R P.372-10
  else if (noise_p->man_made_noise == kQuiet) {
    c = 65.2;
    d = 29.1;
    // Use the RURAL category in Table 2 P.372-10 for the deciles
    noise_p->du_m = 9.2;
    noise_p->dl_m = 4.6;
  } else if (noise_p->man_made_noise == kNoisy) {
    c = 83.2;
    d = 37.5;
    // Use the CITY category in Table 2 P.372-10 for the deciles
    noise_p->du_m = 11.0;
    noise_p->dl_m = 6.7;
  } else {  // If manMadeNoise is any other number then it must be user input
    c = -noise_p->man_made_noise + 204.0;
    d = 0.0;
    // Use the CITY category in Table 2 P.372-10 for the deciles
    noise_p->dl_m = 11.0;
    noise_p->du_m = 6.7;
  }

  // Calculate the man made noise, FaM
  noise_p->fa_m = c - d * std::log10(frequency);
}

// Determine the galactic noise in accordance with Section 5 "Man-made
// noise"
// Table 1 P.372-10.
//
//   INPUT
//     NoiseParams *noise_p
//     double frequency
//
//   OUTPUT
//     noise_p->fa_g - Galactic noise
//     noise_p->du_g - Upper decile deviation of galactic noise
//     noise_p->dl_g - Lower decile deviation of galactic noise
//
//   SUBROUTINES
//     None
static void GalacticNoise(NoiseParams* noise_p, double frequency) {
  double c, d;  // Intermediate values for the calculation of FaG

  // Calculate the galactic noise, FaG
  c = 52.0;
  d = 23.0;
  noise_p->fa_g = c - d * std::log10(frequency);

  // Determine the decile values are set to 2 dB (3/1.282)
  noise_p->du_g = 2.0;
  noise_p->dl_g = 2.0;
}

namespace {

// Reads a table of the coefficient file: a line with its name, followed by
// count numbers, five on each line.
std::vector<double> ReadTable(std::FILE* fp, int count) {
  std::vector<double> table(count);
  char line[256];

  std::fgets(line, 256, fp);
  for (int n = 0; n < count; n += 5) {
    double v[5] = {};
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf %lf %lf", &v[0], &v[1], &v[2], &v[3],
                &v[4]);
    std::copy(v, v + std::min(5, count - n), table.begin() + n);
  }
  return table;
}

}  // namespace

// Read the harmonized coefficient files from Peter Suessman.
// The files have been renamed from Suessman's implementation to COEFFXX.TXT
// from itucofXX.txt, where XX is a two-digit number for the month.
// The names were changed so the binary names and the text file names
// correspond.
// For this implementation of ITU-R P.533-12, the only values that are used
// from these coefficient files are the arrays fakp[][], fakabp[][],
// dud[][][] and fam[][] for the calculation of the atmospheric noise.
//
//   INPUT
//     NoiseParams *noise_p
//     int month
//
//   OUTPUT
//     noise_p->fam
//     noise_p->dud
//     noise_p->fakp
//     noise_p->fakabp
int ReadFamDud(NoiseParams* noise_p, const char* data_file_path, int month) {
  char line[256];

  char coeff_file[22];
  char in_file_path[270];

  std::FILE* fp;

  std::strcpy(in_file_path, data_file_path);

  // We shouldn't modify the given path to the files,
  // let the caller figure it out.
  std::sprintf(coeff_file, "COEFF%02dW.txt", month + 1);
  std::strcat(in_file_path, coeff_file);

  fp = std::fopen(in_file_path, "r");
  if (fp == nullptr) {
    std::printf("ReadFamDud: ERROR Can't find input file - %s\n", in_file_path);

    return kRtnErrOpenCoeffFile;
  }

  // Read the first header line.
  std::fgets(line, 256, fp);

  // Skip the tables that P.372 does not use: if2(10) & xf2(13,76,2),
  // ifm3(10) & xfm3(9,49,2), ie(10) & xe(9,22,2), iesu(10) & xesu(5,55,2),
  // ies(10) & xes(7,61,2), iels(10) & xels(5,55,2), ihpo1(10) &
  // xhpo1(13,29,2), ihpo2(10) & xhpo2(9,55,2) and ihp(10) & xhp(9,37,2).
  constexpr int kSkippedLines =
      400 + 181 + 84 + 114 + 175 + 114 + 155 + 202 + 138;
  for (int n = 0; n < kSkippedLines; n++) {
    std::fgets(line, 256, fp);
  }

  // fakp(29,16,6)
  std::vector<double> table = ReadTable(fp, 29 * 16 * 6);
  for (int i = 0; i < 6; i++) {
    for (int j = 0; j < 16; j++) {
      for (int k = 0; k < 29; k++) {
        noise_p->fakp[i][j][k] = table[16 * 29 * i + 29 * j + k];
      }
    }
  }

  // fakabp(2,6)
  table = ReadTable(fp, 2 * 6);
  for (int j = 0; j < 6; j++) {
    for (int k = 0; k < 2; k++) {
      noise_p->fakabp[j][k] = table[2 * j + k];
    }
  }

  // dud(5,12,5)
  table = ReadTable(fp, 5 * 12 * 5);
  for (int i = 0; i < 5; i++) {
    for (int j = 0; j < 12; j++) {
      for (int k = 0; k < 5; k++) {
        noise_p->dud[i][j][k] = table[5 * 12 * i + 5 * j + k];
      }
    }
  }

  // fam(14,12)
  table = ReadTable(fp, 14 * 12);
  for (int j = 0; j < 12; j++) {
    for (int k = 0; k < 14; k++) {
      noise_p->fam[j][k] = table[14 * j + k];
    }
  }

  std::fclose(fp);

  return kRtnReadFamdudOk;
}

// Return the version of the P533 library.
//
//   INPUT
//    None
//
//   OUTPUT
//    Returns a pointer to the version character string.
//
//   SUBROUTINES
//     None
char const* P372Version() { return "14.3"; }

// Return the compile time of the P533 library.
//
//   INPUT
//     None
//
//   OUTPUT
//     Returns a pointer to the P372 Compile Time string.
//
//   SUBROUTINES
//     None
char const* P372CompileTime() { return __TIMESTAMP__; }

// This is a utility subroutine used to generate the atmospheric noise
// figures in Rec. P.372-14.
// This is a modification of AtmosphericNoise() above that uses the local
// time as the input and outputs the full statistics of atmospheric noise.
//
//   INPUT
//     NoiseParams *noise_p This is used solely to pass in the arrays for the
//     atmospheric noise FamStats *fam_s
//     int lrxmt     Local time (0-23)
//     double rlng   (rad)
//     double rlat   (rad)
//     double frequency (MHz)
//
//   OUTPUT
//     fam_s->Fa  Atmospheric noise
//     fam_s->du  Upper decile deviation of atmospheric noise
//     fam_s->dl  Lower decile deviation of atmospheric noise
//     fam_s->sigma_fam  Standard deviation of values, Fam
//     fam_s->sigma_du   Standard deviations of values of Du
//     fam_s->sigma_dl   Standard deviations of values of Dl
//
//   SUBROUTINES
//     GetFamParameters()
//
// This routine is based on portions of the REC533() routines:
// GENFAM(), GENOIS1(), ANOIS1() and NOISY().
void AtmosphericNoiseLT(NoiseParams* noise_p, FamStats* fam_s, int lrxmt,
                        double rlng, double rlat, double frequency) {
  double slp;  // Interpolation factor
  double fa;   // Linear noise power above kTB in 1 MHz

  FamStats fs_now;  //
  FamStats fs_adj;  //

  // Roll over the local time, lrxmt, if necessary
  if (lrxmt < 0) {
    lrxmt += 24;
  } else if (lrxmt > 23) {
    lrxmt -= 24;
  }
  // The atmospheric noise is determined by:
  //   i) finding the atmospheric noise at the current time block at the
  //    reciever local mean time.
  //   ii) finding the noise for the "adjacent" time block and
  //   iii) iterating between the two noise values.
  // There are 6 time blocks so the modulo 6 keeps the indexes inbounds.
  fs_now.tmblk = (lrxmt / 4) % 6;
  fs_adj.tmblk = (fs_now.tmblk + 1) % 6;

  GetFamParameters(noise_p, &fs_now, rlng, rlat, frequency);
  GetFamParameters(noise_p, &fs_adj, rlng, rlat, frequency);

  // Interpolate is based on the local reciever mean time, lrxmt,
  // and the 4 hour timeblock.
  slp = std::fmod(lrxmt, 4.0) / 4.0;

  // Load the  return structure
  fa = std::pow(10.0, (fs_now.fa / 10.0)) +
       (std::pow(10.0, (fs_adj.fa / 10.0)) -
        std::pow(10.0, (fs_now.fa / 10.0))) *
           slp;
  fam_s->fa = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.du / 10.0)) +
       (std::pow(10.0, (fs_adj.du / 10.0)) -
        std::pow(10.0, (fs_now.du / 10.0))) *
           slp;
  fam_s->du = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.dl / 10.0)) +
       (std::pow(10.0, (fs_adj.dl / 10.0)) -
        std::pow(10.0, (fs_now.dl / 10.0))) *
           slp;
  fam_s->dl = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.sigma_dl / 10.0)) +
       (std::pow(10.0, (fs_adj.sigma_dl / 10.0)) -
        std::pow(10.0, (fs_now.sigma_dl / 10.0))) *
           slp;
  fam_s->sigma_dl = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.sigma_du / 10.0)) +
       (std::pow(10.0, (fs_adj.sigma_du / 10.0)) -
        std::pow(10.0, (fs_now.sigma_du / 10.0))) *
           slp;
  fam_s->sigma_du = 10.0 * std::log10(fa);

  fa = std::pow(10.0, (fs_now.sigma_fam / 10.0)) +
       (std::pow(10.0, (fs_adj.sigma_fam / 10.0)) -
        std::pow(10.0, (fs_now.sigma_fam / 10.0))) *
           slp;
  fam_s->sigma_fam = 10.0 * std::log10(fa);

  // The time block for in the fam_s structure is irrelevant to return
  // so set it to 99 as an indicator.
  fam_s->tmblk = 99;

  return;
}
