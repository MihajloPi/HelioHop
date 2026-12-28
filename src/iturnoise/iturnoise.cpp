#include <sys/stat.h>
#include <sys/types.h>

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
// #include <unistd.h>

#include "common.h"
#include "iturnoise.h"
#include "noise.h"

constexpr int kPrintAll = 100;

// Path separator, and the command that creates a directory with its parents
#ifdef _WIN32
#define PATHSEP "\\"
#define MKDIR "mkdir"
#else
#define PATHSEP "/"
#define MKDIR "mkdir -p"
#endif

static void PrintCSVLine(int month, int hour, double freq, double rlat,
                         double rlng, double* out);
static void PrintCSVHeader(const char* p372_ver, const char* p372_compt);
static void PrintUsage();
static int RunAtmosNoiseMonths(char* datafilepath);
static void FindVd(double freq, double c[5], double d[5], double* v_d,
                   double* sigma_v_d);

// main() - This program takes command line arguments and runs the P372
//   calculation engine
//
//   INPUT
//     Argument 1:  month (1 to 12))
//     Argument 2:  hour (1 to 24 (UTC))
//     Argument 3:  frequency (0.01 to 30 MHz)
//     Argument 4:  latitude (degrees)
//     Argument 5:  longitude (degrees)
//     Argument 6:  man-made noise 0-5 or value of man-made noise (dB)
//             CITY         0.0
//             RESIDENTIAL  1.0
//             RURAL        2.0
//             QUIETRURAL   3.0
//             NOISY        4.0
//             QUIET        5.0
//     Argument 7:  data file path in double quotes, without a trailing
//                  back slash
//     Argument 8:  print flag
//             0  Do not print
//             1  Print the results to stdout
//             2  Print the results to MakeNoiseOut.txt
//             3  Print a CSV header and line
//             4  Print a CSV line
//   OUTPUT
//     The output is printed to stdout depending on the print flag
//
//   Example: heliohop-noise 1 14 1.0 40.0 165.0 0 "G:\\User\\Data"
//            Calculation made for January 14th hour (UTC)
//            at 40 degrees North and 165 degrees East
//
//       ITU-R Study Group 3: Radiowave Propagation
//
//           Analysis: 19/6/20 - 13:34:31
//           P372 Version:      14.1
//           P372 Compile Time: Fri Jun 19 10:57:00 2020
//
//       JAN : 13 (UTC) at 40.000000 (deg lat) 165.000000 (deg long)
//       [FaA]  Noise Component (Atmospheric): 60.732650
//       [DuA]  Upper Decile    (Atmospheric): 10.600910
//       [DlA]  Upper Decile    (Atmospheric): 8.277667
//       [FaM]  Noise Component    (Man-Made): 76.800000
//       [DuM]  Upper Decile       (Man-Made): 11.000000
//       [DlM]  Lower Decile       (Man-Made): 6.700000
//       [FaG]  Noise Component    (Galactic): 52.000000
//       [DuG]  Upper Decile       (Galactic): 2.000000
//       [DlG]  Lower Decile       (Galactic): 2.000000
//       [FamT] Noise                 (Total): 76.986526
//       [DuT]  Upper Decile          (Total): 10.940193
//       [DlT]  Lower Decile          (Total): 6.573930
//
//   These software methods for the prediction of the performance of HF
//   circuits based on Recommendations ITU-R P.533-14 and P.372-13
//   The ITURHFProp, P533 and P372 software has been developed
//   collaboratively by participants in ITU-R Study Group 3. It may be used
//   by implementers in their implementation of the Recommendation as well
//   as in revisions of the specific original Recommendation and in other
//   ITU Recommendations, free from any copyright assertions.
//
//   This software is provided “as is” WITH NO WARRANTIES, EXPRESS OR
//   IMPLIED, INCLUDING BUT NOT LIMITED TO, THE WARRANTIES OF
//   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
//   OF INTELLECTUAL PROPERTY RIGHTS.
//
//   The ITU shall not be held liable in any event for any damages
//   whatsoever (including, without limitation, damages for loss of profits,
//   business interruption, loss of information, or any other pecuniary
//   loss) arising out of or related to use of the software.
//
//   Behm 2022
int main(int argc, char* argv[]) {
  int pntflag = kMnPrintToStdOut;
  int mnpntflag = kMnPrintToStdOut;

  int month;
  int hour;
  int retval;

  double lat, lng;
  double rlat, rlng;
  double freq;
  double mmnoise;
  double out[12];

  char datafilepath[256];

  const char* p372_ver;
  const char* p372_compt;

  struct stat sb;

  // Then the user wants to run all the tables necessary to create the
  // Atmospheric noise Figures in Recommendation P.372-14
  // Assume that the only argument given is the path to the data files
  if (argc == 2) {
    std::sprintf(&datafilepath[0], "%s" PATHSEP, argv[1]);

    RunAtmosNoiseMonths(&datafilepath[0]);

    return kRtnIturnoiseOk;

  }  // argc == 2

  // Are there enough command line arguments to proceed?
  if (argc > 6) {
    month = std::atoi(argv[1]) - 1;
    if ((month < 0) || (month > 11)) {
      std::printf("heliohop-noise: Error: Month (%d) Out of Range (1 to 12) ",
                  month + 1);
      return kRtnErrMonth;
    }

    hour = std::atoi(argv[2]) - 1;
    if ((hour < 0) || (hour > 23)) {
      std::printf(
          "heliohop-noise: Error: Hour (%d (UTC)) Out of Range (1 to 24 UTC) ",
          hour + 1);
      return kRtnErrMonth;
    }

    freq = std::atof(argv[3]);
    if ((freq < 0.01) || (freq > 30)) {
      std::printf(
          "heliohop-noise: Error: Frequency (%5.4f (MHz)) Out of Range (0.01 "
          "to 30 "
          "MHz) ",
          freq);
      return kRtnErrMonth;
    }

    lat = std::atof(argv[4]);
    if ((lat < -90.0) || (lat > 90.0)) {
      std::printf(
          "heliohop-noise: Error: Latitude (%5.4f (degrees)) Out of Range (-90 "
          "to "
          "90 degrees) ",
          lat);
      return kRtnErrMonth;
    } else {
      rlat = lat * kDegToRad;
    }

    lng = std::atof(argv[5]);
    if ((lng < -180.0) || (lng > 180.0)) {
      std::printf(
          "heliohop-noise: Error: Longitude (%5.4f (degrees)) Out of Range "
          "(-180 to "
          "180 degrees) ",
          lng);
      return kRtnErrMonth;
    } else {
      rlng = lng * kDegToRad;
    }

    mmnoise = std::atof(argv[6]);  //

    std::sprintf(&datafilepath[0], "%s" PATHSEP, argv[7]);
    if (stat(datafilepath, &sb)) {  // Check to see if the directory exists
      std::printf("heliohop-noise: Error: Data file path %s does not exist\n",
                  datafilepath);
      return kRtnErrBadDataFilePath;
    }

    if (argc >= 9) {
      pntflag = std::atoi(argv[8]);

      switch (pntflag) {
        case 0:
          // Passthru print flag to  MakeNoise()
          mnpntflag = kMnNoPrint;
          break;
        case 1:
          // Passthru print flag to  MakeNoise()
          mnpntflag = kMnPrintToStdOut;
          break;
        case 2:
          // Passthru print flag to  MakeNoise()
          mnpntflag = kMnPrintToFile;
          break;
        case 3:
          pntflag = kPrintCsvAll;
          break;
        case 4:
          pntflag = kPrintCsv;
          break;
        default:
          // Passthru print flag to  MakeNoise()
          mnpntflag = kMnPrintToStdOut;
      }
    }

    if ((pntflag == kPrintCsv) || (pntflag == kPrintCsvAll)) {
      // Tell MakeNoise() not to print that the printing will be here
      mnpntflag = kMnNoPrint;
    }

    // Load the version and compile time of the P372 library
    p372_ver = P372Version();
    p372_compt = P372CompileTime();

    // Run MakeNoise() which calculates the noise parameters for a single point
    retval = MakeNoise(month, hour, lat, lng, freq, mmnoise, datafilepath,
                       &out[0], mnpntflag);

    if (retval == kRtnMakeNoiseOk) {
      if (pntflag == kPrintCsvAll) {
        PrintCSVHeader(p372_ver, p372_compt);
      }
      if ((pntflag == kPrintCsv) || (pntflag == kPrintCsvAll)) {
        PrintCSVLine(month, hour, freq, rlat, rlng, &out[0]);
      }
    }
  } else {
    std::printf(
        "heliohop-noise: ERROR: Insufficient number (%d) of command line "
        "arguments, "
        "7 required.\n",
        argc);
    std::printf("\n");
    PrintUsage();
    return kRtnErrCommandLineArgs;
  }

  return retval;
}

// Creates a directory and its parents.
static void MakeDirectory(const char* path) {
  const std::string command = std::string(MKDIR " ") + path;
  if (std::system(command.c_str()) != 0) {
    std::printf("heliohop-noise: Can't create directory %s\n", path);
  }
}

// RunMonths - Outputs the files necessary to parse to create Recommendation
//       P.372-14 Figures of atmospheric noise.
//
//   INPUT
//     char * datafilepath Pointer to the CCIR data files
//
//   OUTPUT
//     12 P.372-14 Atmospheric Noice a) Figure Data Files
//     12 P.372-14 Atmospheric Noice b) Figure Data Files
//     12 P.372-14 Atmospheric Noice c) Figure Data Files
//
// CAUTION: This routine relies on the code in noise.cpp and specifically the
// subroutine AtmosphericNoise(). Any modifications to AtmosphericNoise()
// need to be accounted for here and in utility program AtmosphericNoiseLT()
// which was a direct copy of AtmosphericNoice() as of June 2020 Ver 14.1.
static int RunAtmosNoiseMonths(char* datafilepath) {
  std::FILE* fp = nullptr;
  std::FILE* fp_v_d = nullptr;
  std::FILE* fp_sigma_v_d = nullptr;

  int i;
  int dummy = 0;
  int s, tb;  // s = season and tb = timeblock counter for reading V_d and
              // sigma_V_d data
  int retval;
  int fn = 41;  // Number of elements in the f_log array below

  NoiseParams noise_p;
  FamStats fam_s;

  double freq;
  double rlat, rlng;
  double v_d, sigma_v_d;

  double c[4][6][5];
  double d[4][6][5];

  char line[256];
  char strl[5][256];

  // Frequency array that will be used for b) and c) Figure data generation
  double f_log[41] = {0.01, 0.015, 0.02, 0.025, 0.03, 0.035, 0.04, 0.05, 0.06,
                      0.07, 0.08,  0.09, 0.1,   0.15, 0.2,   0.25, 0.3,  0.35,
                      0.4,  0.5,   0.6,  0.7,   0.8,  0.9,   1.0,  1.5,  2.0,
                      2.5,  3.0,   3.5,  4.0,   5.0,  6.0,   7.0,  8.0,  9.0,
                      10.0, 15.0,  20.0, 25.0,  30.0};

  // Variables specific to the code fragment from AtmosphericNoise()
  // for the b) figure data generation
  double pz, px, cz = 0.0;
  double u[2];
  double fam[11];  // Output array for b) figure data generation
  double fam_1mhz;
  // End Variables for code fragment from AtmosphericNoise()

  std::tm* ntime;
  std::time_t tm;

  char ntimestr[64];

  char outputfilename[512];
  char acsvfilepath[256];
  char bcsvfilepath[256];
  char ccsvfilepath[256];
  char v_d_file_path[256];
  char sigma_v_d_file_path[256];

  struct stat st = {};

  // Open output file directories if necessary
  // The file structure for output files is static
  std::sprintf(acsvfilepath, "%s",
               "." PATHSEP "P372_figures" PATHSEP "a" PATHSEP "csv" PATHSEP);
  std::sprintf(bcsvfilepath, "%s",
               "." PATHSEP "P372_figures" PATHSEP "b" PATHSEP "csv" PATHSEP);
  std::sprintf(ccsvfilepath, "%s",
               "." PATHSEP "P372_figures" PATHSEP "c" PATHSEP "csv" PATHSEP);

  // Check to see if the A csv directory exists
  if (stat(acsvfilepath, &st) == -1) MakeDirectory(acsvfilepath);

  // Check to see if the B csv directory exists
  if (stat(bcsvfilepath, &st) == -1) MakeDirectory(bcsvfilepath);

  // Check to see if the C csv directory exists
  if (stat(ccsvfilepath, &st) == -1) MakeDirectory(ccsvfilepath);

  // End opening output file directories

  //////////////////////////////////////////////////////////////////////////////
  // Open and read the V_d.txt and sigma_V_d.txt input files
  // NOTE: The data in V_d.txt and sigma_V_d.txt are not in the CCIR coefficeint
  // files. They have been extracted from NTIA Report 85-173 which contains
  // the Behm verified CCIR coefficient data that is used throughout in
  // RunITURHFProp().
  std::sprintf(v_d_file_path, "%s" PATHSEP "%s", datafilepath, "V_d.txt");
  fp_v_d = std::fopen(v_d_file_path, "r");
  if (fp_v_d == nullptr) {
    std::printf("heliohop-noise: Error: Can't open input file %s (%s)\n",
                v_d_file_path, std::strerror(errno));
    return kRtnErrVDCantOpenFile;
  }

  std::sprintf(sigma_v_d_file_path, "%s" PATHSEP "%s", datafilepath,
               "sigma_V_d.txt");
  fp_sigma_v_d = std::fopen(sigma_v_d_file_path, "r");
  if (fp_sigma_v_d == nullptr) {
    std::printf("heliohop-noise: Error: Can't open input file %s (%s)\n",
                sigma_v_d_file_path, std::strerror(errno));
    return kRtnErrSigmaVDCantOpenFile;
  }

  tb = 0;
  s = 0;
  while (fscanf(fp_v_d, "%[^\n] ", line) != EOF) {
    if (std::sscanf(line, "%d %d %s %s %s %s %s", &dummy, &dummy, strl[4],
                    strl[3], strl[2], strl[1], strl[0]) != 7) {
      // Add error handling
    }

    for (i = 0; i < 5; i++) {
      c[s][tb][i] = std::atof(strl[i]);
    }

    tb += 1;
    if (tb == 6) {
      tb = 0;
      s += 1;
    }
  }

  tb = 0;
  s = 0;
  while (fscanf(fp_sigma_v_d, "%[^\n] ", line) != EOF) {
    if (std::sscanf(line, "%d %d %s %s %s %s %s", &dummy, &dummy, strl[4],
                    strl[3], strl[2], strl[1], strl[0]) != 7) {
      // Add error handling
    }

    for (i = 0; i < 5; i++) {
      d[s][tb][i] = std::atof(strl[i]);
    }

    tb += 1;
    if (tb == 6) {
      tb = 0;
      s += 1;
    }
  }

  // End open and reading input files
  //////////////////////////////////////////////////////////////////////////////

  // Allocate the memory in the noise structure
  retval = AllocateNoiseMemory(&noise_p);
  if (retval != kRtnAllocateP372Ok) {
    return kRtnErrAllocateNoise;
  }

  // Initialize Noise from the P372 library
  InitializeNoise(&noise_p);
  // End Initialize Noise

  // Get the time to time stamp the output files.
  tm = std::time(nullptr);
  ntime = std::localtime(&tm);

  // User feedback
  std::printf("************************************************************\n");
  std::printf("                    ITU-R Study Group 3\n");
  std::printf("************************************************************\n");
  std::printf("         heliohop-noise: P372 Figure Data Generator\n");
  std::sprintf(ntimestr, "%0d/%0d/%0d %02d:%02d:%02d", ntime->tm_mday,
               ntime->tm_mon + 1, ntime->tm_year - 100, ntime->tm_hour,
               ntime->tm_min, ntime->tm_sec);
  std::printf("         Creation: %s\n", ntimestr);
  std::printf("************************************************************\n");
  std::printf("\nBegin Data Generation for a) Figures\n");

  // Make a filename compatible string from the time stamp
  // to be used in the loops below
  std::sprintf(ntimestr, "%0d%0d%0dd-%02d%02d%02dt", ntime->tm_mday,
               ntime->tm_mon + 1, ntime->tm_year - 100, ntime->tm_hour,
               ntime->tm_min, ntime->tm_sec);

  // Initialize variables
  noise_p.man_made_noise = kRural;
  freq = 1.0;

  //         Generate a) Figure Data
  // Expected values of atmospheric noise, Fam (dB above kT_0B at 1MHz)

  for (int m = 0; m < 12; m += 3) {
    // Read in the atmospheric coefficients for the particular month.
    // The subroutine ReadFamDud() is from the P372 library
    retval = ReadFamDud(&noise_p, datafilepath, m);
    if (retval != kRtnReadFamdudOk) {
      return retval;
    }

    for (int h = 0; h <= 23; h += 4) {  // hour local time

      std::sprintf(outputfilename, "%sa_%0dm%0dh.csv", acsvfilepath, m + 1, h);
      fp = std::fopen(outputfilename, "w");
      if (fp == nullptr) {
        std::printf("heliohop-noise: Error: Can't open output file %s (%s)\n",
                    outputfilename, std::strerror(errno));
        return kRtnErrCantOpenFile;
      }

      // The file is open proceed
      // User feedback
      std::printf("Writing file %s\n", outputfilename);

      // Write the column headings to the file
      std::fprintf(fp, "month,hour,freq,latitude,longitude,FaA\n");

      for (int ilat = -90; ilat <= 90; ilat++) {  //
        rlat = ilat * kDegToRad;
        for (int ilng = -180; ilng <= 180; ilng++) {  //
          rlng = ilng * kDegToRad;

          // Call the AtmosphericNoiseLT() from the P372 library
          // Which calculates the atmospheric noise and returns the full
          // statistics.
          AtmosphericNoiseLT(&noise_p, &fam_s, h, rlng, rlat, freq);

          // Write the data out to the file
          std::fprintf(fp, "%d, %d, %5.4f, %5.4f, %5.4f, %5.4f\n", m + 1, h,
                       freq, rlat * kRadToDeg, rlng * kRadToDeg, fam_s.fa);

        }  //  End Longitude loop
      }  // End Latitude loop

      std::fclose(fp);

    }  // End hour for
  }  // End month for

  // End Generate a) Figure Data

  // User feedback
  std::printf("heliohop-noise: Data for a) Figures Complete\n");
  std::printf("\nBegin Data Generation for b) Figures\n");

  // For the b) and c) plots a location is required
  // Boulder, Colorado
  rlat = 40.015744 * kDegToRad;
  rlng = -105.27932 * kDegToRad;

  //     Generate b) Figure Data
  // Variation of radio noise with Frequency

  for (int m = 0; m < 12; m += 3) {
    // Read in the atmospheric coefficients for the particular month.
    // The subroutine ReadFamDud() is from the P372 library
    retval = ReadFamDud(&noise_p, datafilepath, m);
    if (retval != kRtnReadFamdudOk) {
      return retval;
    }

    for (int h = 0; h <= 23; h += 4) {  // hour local time

      std::sprintf(outputfilename, "%sb_%0dm%0dh.csv", bcsvfilepath, m + 1, h);
      fp = std::fopen(outputfilename, "w");
      if (fp == nullptr) {
        std::printf("heliohop-noise: Error: Can't open output file %s (%s)\n",
                    outputfilename, std::strerror(errno));
        return kRtnErrCantOpenFile;
      }

      // The file is open proceed
      // User feedback
      std::printf("Writing file %s\n", outputfilename);

      // Write the column headings to the file
      std::fprintf(fp,
                   "month,hour,freq,latitude,longitude,Fam5,Fam10,Fam20,Fam30,"
                   "Fam40,Fam50,Fam60,Fam70,Fam80,Fam90,Fam100\n");

      for (int f = 0; f < fn; f++) {  //
        for (int f1 = 0; f1 <= 10; f1++) {
          // Fam1MHz range 10 to 100 dB by 10 dB except the first
          if (f1 == 0) {
            fam_1mhz = 5.0;
          } else {
            fam_1mhz = f1 * 10.0;
          }

          // Set the time block to the current local time, the h loop
          fam_s.tmblk = static_cast<int>(
              h / 4.0);  // Set the timeblock to the correct 4 hour block

          // Code from AtmosphericNoise()

          // Determine if the reciever latitude is positive or negative
          if (rlat < 0) {
            i = fam_s.tmblk + 6;  // TIMEBLOCKINDX=TIMEBLOCKINDX+6
          } else {
            i = fam_s.tmblk;  // TIMEBLOCKINDX=TIMEBLOCKINDX
          }

          // for k = 0 then U1 = -0.75
          // for k = 1 then U1 = U
          u[0] = -0.75;
          u[1] = (8.0 * std::pow(2.0, std::log10(f_log[f])) - 11.0) /
                 4.0;  // U = (8. * 2.**X - 11.)/4. where X = ALOG10(FREQ)
          // Please See Page 5
          // NBS Tech Note 318 Lucas and Harper
          // "A Numerical Representation of CCIR Report 322 High Frequeny (3-30
          // Mc/s) Atmospheric Radio Noise Data"
          for (int k = 0; k < 2; k++) {
            pz = u[k] * noise_p.fam[i][0] +
                 noise_p.fam[i][1];  // PZ = U1*FAM(1,TIMEBLOCKINDX) +
                                     // FAM(2,TIMEBLOCKINDX)
            px = u[k] * noise_p.fam[i][7] +
                 noise_p.fam[i][8];  // PX = U1*FAM(8,TIMEBLOCKINDX) +
                                     // FAM(9,TIMEBLOCKINDX)

            for (int j = 2; j < 7; j++) {
              pz = u[k] * pz +
                   noise_p.fam[i][j];  // PZ = U1*PZ + FAM(I,TIMEBLOCKINDX)
              px =
                  u[k] * px +
                  noise_p.fam[i][j + 7];  // PX = U1*PX + FAM(I+7,TIMEBLOCKINDX)
            }  // j=2,6

            if (k == 0) {
              cz = fam_1mhz * (2.0 - pz) - px;
              // U1 = U
            }
          }  // k=0,1

          // Frequency variation of atmospheric noise
          fam[f1] = cz * pz + px;
          // Code from AtmosphericNoise()

        }  // End Fam1MHz loop

        // Print out all Fam1MHz data for this frequency
        std::fprintf(fp,
                     "%d, %d, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, "
                     "%5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f\n",
                     m + 1, h, f_log[f], rlat * kRadToDeg, rlng * kRadToDeg,
                     fam[0], fam[1], fam[2], fam[3], fam[4], fam[5], fam[6],
                     fam[7], fam[8], fam[9], fam[10]);

      }  // End f loop
    }  // End h loop

    std::fclose(fp);

  }  // End m loop

  // User feedback
  std::printf("heliohop-noise: Data for b) Figures Complete\n");
  std::printf("\nBegin Data Generation for c) Figures\n");

  //    Generate c) Figure Data
  // Data Noise Variability and Character

  for (int m = 0; m < 12; m += 3) {
    // Set the season index, s, for the c and d arrays
    s = m / 3;

    // Read in the atmospheric coefficients for the particular month.
    // The subroutine ReadFamDud() is from the P372 library
    retval = ReadFamDud(&noise_p, datafilepath, m);
    if (retval != kRtnReadFamdudOk) {
      return retval;
    }

    for (int h = 0; h <= 23; h += 4) {  // hour local time

      // Set the time block index, tb, for the c and d arrays
      tb = h / 4;

      std::sprintf(outputfilename, "%sc_%0dm%0dh.csv", ccsvfilepath, m + 1, h);
      fp = std::fopen(outputfilename, "w");
      if (fp == nullptr) {
        std::printf("heliohop-noise: Error: Can't open output file %s (%s)\n",
                    outputfilename, std::strerror(errno));
        return kRtnErrCantOpenFile;
      }

      // The file is open proceed
      // User feedback
      std::printf("Writing file %s\n", outputfilename);

      // Write the column headings to the file
      std::fprintf(fp,
                   "month,hour,freq,latitude,longitude,FaA,DuA,DlA,sigmaFaA,"
                   "sigmaDuA,sigmaDlA,V_d,sigma_V_d\n");

      for (int f = 0; f < fn; f++) {  //

        // Call the AtmosphericNoiseLT() from the P372 library
        // Which calculates the atmospheric noise and returns the full
        // statistics.
        AtmosphericNoiseLT(&noise_p, &fam_s, h, rlng, rlat, f_log[f]);

        // Determine V_d and sigma_V_d
        FindVd(f_log[f], c[s][tb], d[s][tb], &v_d, &sigma_v_d);

        // Write the data out to the file
        std::fprintf(fp,
                     "%d, %d, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, "
                     "%5.4f, %5.4f, %5.4f, %5.4f\n",
                     m + 1, h, f_log[f], rlat * kRadToDeg, rlng * kRadToDeg,
                     fam_s.fa, fam_s.du, fam_s.dl, fam_s.sigma_fam,
                     fam_s.sigma_du, fam_s.sigma_dl, v_d, sigma_v_d);

      }  // End frequency loop

      std::fclose(fp);

    }  // End hour for
  }  // End month for

  // End Generate c) Figure Data

  std::fclose(fp_v_d);
  std::fclose(fp_sigma_v_d);

  // User feedback
  std::printf("heliohop-noise: Data for c) Figures Complete\n");
  std::printf("\n*** End heliohop-noise Data Generation ***\n");

  return kRtnAtmosFilesOk;
}

// PrintUsage - Prints a brief summary of how to use ITURNoise()
//
//   INPUT
//     none
//
//   OUTPUT
//     none
static void PrintUsage() {
  std::printf(
      "************************************************************************"
      "******\n");
  std::printf("\t\tITU-R Study Group 3: Radiowave Propagation\n");
  std::printf(
      "************************************************************************"
      "******\n");
  std::printf("\n");
  std::printf(
      "USEAGE: heliohop-noise [month] [hour] [frequency] [latitude] "
      "[longitude]\n");
  std::printf("\t\t[man-made noise] [data file path] [print flag]\n");
  std::printf("\n");
  std::printf("\tArgument 1:  month (1 to 12)\n");
  std::printf("\tArgument 2:  hour (1 to 24 (UTC))\n");
  std::printf("\tArgument 3:  frequency (0.01 to 30.0 (MHz))\n");
  std::printf("\tArgument 4:  latitude (degrees decimal)\n");
  std::printf("\tArgument 5:  longitude (degrees decimal)\n");
  std::printf(
      "\tArgument 6:  man-made noise 0-5 or value of man-made noise (- dB)\n");
  std::printf("\t\t0.0\tCity\n");
  std::printf("\t\t1.0\tResidential\n");
  std::printf("\t\t2.0\tRural\n");
  std::printf("\t\t3.0\tQuiet Rural\n");
  std::printf("\t\t4.0\tNoisy\n");
  std::printf("\t\t5.0\tQuiet\n");
  std::printf(
      "\tArgument 7:  data file path within double quotes without trailing "
      "back slash\n");
  std::printf("\tArgument 8:  print flag 0-4 [Optional]\n");
  std::printf("\t\t0\tNo Output\n");
  std::printf("\t\t1\tPrint Detailed output to stdout\n");
  std::printf("\t\t2\tPrint Detailed outpout to file .\\MakeNoiseOut.txt\n");
  std::printf("\t\t3\tPrint CSV output with Header\n");
  std::printf("\t\t4\tPrint CSV output without Header\n");
  std::printf("\n");
  std::printf(
      "Example: heliohop-noise 1 14 1.0 40.0 165.0 0 \"G:\\User\\Data\" 1\n");
  std::printf("\t\tCalculation made for January 14th hour (UTC) \n");
  std::printf("\t\tat 40 degrees North and 165 degrees East\n");
  std::printf("\t\tfor 1.0 MHz print detailed output to stdout\n");
  std::printf("\n");
  std::printf(
      "************************************************************************"
      "******\n");

  return;
}

// PrintCSVHeader - Prints a summary of the CSV output columns
//
//   INPUT
//     none
//
//   OUTPUT
//     none
static void PrintCSVHeader(const char* p372_ver, const char* p372_compt) {
  std::tm* ntime;
  std::time_t tm;

  char ntimestr[64];

  // Get the time to time stamp the output files.
  tm = std::time(nullptr);
  ntime = std::localtime(&tm);
  std::sprintf(ntimestr, "%d/%d/%d - %02d:%02d:%02d", ntime->tm_mday,
               ntime->tm_mon + 1, ntime->tm_year - 100, ntime->tm_hour,
               ntime->tm_min, ntime->tm_sec);

  std::printf(
      "************************************************************************"
      "******\n");
  std::printf("\t\tITU-R Study Group 3: Radiowave Propagation\n");
  std::printf(
      "************************************************************************"
      "******\n");
  std::printf("\t\tAnalysis: %s\n", ntimestr);
  std::printf("\t\tP372 Version:      %s\n", p372_ver);
  std::printf("\t\tP372 Compile Time: %s\n", p372_compt);
  std::printf(
      "************************************************************************"
      "******\n");

  std::printf("Column 1:  Month\n");
  std::printf("Column 2:  Hour (UTC)\n");
  std::printf("Column 3:  Frequency (MHz)\n");
  std::printf("Column 4:  Latitude (deg)\n");
  std::printf("Column 5:  Longitude (deg)\n");
  std::printf("Column 6:  [FaA]  Noise Component (Atmospheric)\n");
  std::printf("Column 7:  [DuA]  Upper Decile    (Atmospheric)\n");
  std::printf("Column 8:  [DlA]  Upper Decile    (Atmospheric)\n");
  std::printf("Column 9:  [FaM]  Noise Component    (Man-Made)\n");
  std::printf("Column 10: [DuM]  Upper Decile       (Man-Made)\n");
  std::printf("Column 11: [DlM]  Lower Decile       (Man-Made) \n");
  std::printf("Column 12: [FaG]  Noise Component    (Galactic) \n");
  std::printf("Column 13: [DuG]  Upper Decile       (Galactic) \n");
  std::printf("Column 14: [DlG]  Lower Decile       (Galactic) \n");
  std::printf("Column 15: [FamT] Noise                 (Total)\n");
  std::printf("Column 16: [DuT]  Upper Decile          (Total)\n");
  std::printf("Column 17: [DlT]  Lower Decile          (Total)\n");
  std::printf(
      "************************************************************************"
      "******\n");

  return;
}

// PrintUsage - Prints a CSV line to a file
//
//   INPUT
//     FILE *fp        Pointer to a file
//     int month       Month index (0 to 11)
//     int hour        Hour inde (0 to 23)
//     double freq     Frequency (MHz)
//     double rlat     Latitude (radians)
//     double rlng     Longitude (radians)
//     double * out Pointer to a 12 element array that contains the P372
//     calculation
//
//   OUTPUT
//     none
static void PrintCSVLine(int month, int hour, double freq, double rlat,
                         double rlng, double* out) {
  std::printf(
      "%d, %d, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f, "
      "%5.4f, %5.4f, %5.4f, %5.4f, %5.4f, %5.4f\n",
      month + 1, hour, freq, rlat * kRadToDeg, rlng * kRadToDeg, out[0], out[1],
      out[2], out[3], out[4], out[5], out[6], out[7], out[8], out[9], out[10],
      out[11]);

  return;
}

// FindV_d - Calculates (30) and (31) from NTIA Report 85-173
//      "Atmospheric Radio Noise: Worldwide Levels and Other
//      Characteristics"
//
//   INPUT
//     freq    frequency (MHz)
//     c       5 coefficients for (30) for a given time block and season
//     d       5 coefficients for (31) for a given time block and season
//
//   OUTPUT
//     V_d         Voltage deviation, which is the ratio of the
//           root mean square envelope voltage to the average noise envelope
//           voltage
//     sigma_V_d   The std deviation of V_d
static void FindVd(double freq, double c[5], double d[5], double* v_d,
                   double* sigma_v_d) {
  double x, x2, x3, x4;

  x = std::log10(freq);

  x2 = x * x;
  x3 = x2 * x;
  x4 = x3 * x;

  *v_d = c[0] + c[1] * x + c[2] * x2 + c[3] * x3 + c[4] * x4;

  *sigma_v_d = d[0] + d[1] * x + d[2] * x2 + d[3] * x3 + d[4] * x4;

  return;
}