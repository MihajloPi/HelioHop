#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "read_coeff.h"

constexpr double kPi = 3.14159265358979323846264338327950288419716939937510582;
constexpr double kRadToDeg = 180.0 / kPi;
constexpr double kDegToRad = kPi / 180.0;

void WriteHeader(std::FILE* fp);
void WriteData(std::FILE* fp, double fa, double lng, double lat);

int main() {
  double lat, lng, q;
  double zz[29];
  double r;
  double fam_1mhz;
  double px, pz, cz;
  double u[2];
  double frequency;
  double fa;

  int lm, ln;
  int ilat, ilng;
  int j, k;
  int tmblklng, tmblklat;

  char out_file[64];

  struct IonoCoeff coeff;

  long what_to_read;

  std::FILE* fp;

  // Open output file
  std::strcpy(out_file, "FAKP.out");
  fp = std::fopen(out_file, "w");
  if (fp == nullptr) {
    std::printf("FAKP: ERROR Can't oen output file - %s\n", out_file);
    std::printf("Press Enter...");
    std::getchar();
    return 1;
  };

  WriteHeader(fp);

  // Clear the coeff structure
  NullCoeffArrays(&coeff);

  what_to_read = kGetFakp | kGetFakabp | kGetDud | kGetFam;

  ReadCoeff(&coeff, 4, what_to_read);

  /////////////////////////////////////////
  // Do something with this wonderful data.
  /////////////////////////////////////////

  // frequency
  frequency = 1.0;  // MHz

  // Time Block
  tmblklng = 0;

  lm = 29;
  ln = 15;

  for (ilat = -90; ilat <= 90; ilat++) {  // latitude
    lat = ilat * kDegToRad;
    for (ilng = 0; ilng <= 360; ilng++) {  // longitude
      // The longitude used here is the geographic east longitude (0 to 2*PI
      // radians) Initialize the temp, q, as half the geographic east longitude
      lng = (ilng)*kDegToRad;
      if (lng < 0.0) {
        q = (lng + 2.0 * kPi) / 2.0;
      } else {
        q = lng / 2.0;
      };

      // Calculate the longitude series
      for (j = 0; j < lm; j++) {
        zz[j] = 0.0;  // Initialize ZZ[j]
        r = 0.0;
        for (k = 0; k < ln; k++) {
          r = r + std::sin((k + 1) * q) * coeff.fakp[tmblklng][k][j];
        }
        zz[j] = r + coeff.fakp[tmblklng][15][j];
      };

      // Calculate the latitude series
      // Reuse the temp, q, as the latitude plus 90 degrees
      q = (lat + kPi / 2.0);

      r = 0.0;
      for (j = 0; j < lm; j++) {
        r = r + std::sin((j + 1) * q) * zz[j];
      }
      // Final Fourier series calculation (Note the linear nomalization using
      // fakabp values)
      fam_1mhz = r + coeff.fakabp[tmblklng][0] + coeff.fakabp[tmblklng][1] * q;

      // Determine if the reciever latitude is positive or negative
      if (lat < 0) {
        tmblklat = tmblklng + 6;  // TIMEBLOCKINDX=TIMEBLOCKINDX+6
      } else {
        tmblklat = tmblklng;  // TIMEBLOCKINDX=TIMEBLOCKINDX
      }
      // for k = 0 then U1 = -0.75
      // for k = 1 then U1 = U
      u[0] = -0.75;
      u[1] = (8.0 * std::pow(2.0, std::log10(frequency)) - 11.0) /
             4.0;  // U = (8. * 2.**X - 11.)/4. where X = ALOG10(FREQ)
      // Please See Page 5
      // NBS Tech Note 318 Lucas and Harper
      // "A Numerical Representation of CCIR Report 322 High Frequeny (3-30
      // Mc/s) Atmospheric Radio Noise Data"
      for (k = 0; k < 2; k++) {
        pz = u[k] * coeff.fam[tmblklat][0] +
             coeff.fam[tmblklat][1];  // PZ = U1*FAM(1,TIMEBLOCKINDX) +
                                      // FAM(2,TIMEBLOCKINDX)
        px = u[k] * coeff.fam[tmblklat][7] +
             coeff.fam[tmblklat][8];  // PX = U1*FAM(8,TIMEBLOCKINDX) +
                                      // FAM(9,TIMEBLOCKINDX)

        for (j = 2; j < 7; j++) {
          pz = u[k] * pz +
               coeff.fam[tmblklat][j];  // PZ = U1*PZ + FAM(I,TIMEBLOCKINDX)
          px =
              u[k] * px +
              coeff
                  .fam[tmblklat][j + 7];  // PX = U1*PX + FAM(I+7,TIMEBLOCKINDX)
        };  // j=2,6

        if (k == 0) {
          cz = fam_1mhz * (2.0 - pz) - px;
          // U1 = U
        }
      };  // k=0,1

      // Frequency variation of atmospheric noise
      fa = cz * pz + px;

      WriteData(fp, fa, lng, lat);

      std::printf("\r%d %d", ilat, ilng);
    }
  }
  ////////////////////////////////////////

  FreeCoeffArrays(&coeff);

  std::fclose(fp);
};

void WriteHeader(std::FILE* fp) {
  std::fprintf(fp, "latitude, longitude (0 - 360 E), Noise\n");
};

void WriteData(std::FILE* fp, double fa, double lng, double lat) {
  std::fprintf(fp, "%f, %f, %f\n", lat, lng, fa);
};
