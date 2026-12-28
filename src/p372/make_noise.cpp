#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "common.h"
#include "noise.h"

static void PrintFam(std::FILE* fp, NoiseParams* noise_p, int month, int hour,
                     double lng, double lat, double freq, char* ntimestr,
                     const char* p372_ver, const char* p372_compt);

// Stand alone subroutine to use the P.372-14 method.
//
//   INPUT
//     int month
//     int hour
//     double lat        (degrees)
//     double lng        (degrees)
//     double freq       (MHz)
//     double mmnoise
//     char* datafilepath
//     int pntflag
//
//   OUTPUT
//     double* out
//       Pointer to an array of 12 doubles.
int MakeNoise(int month, int hour, double lat, double lng, double freq,
              double mmnoise, char* datafilepath, double* out, int pntflag) {
  std::FILE* fp;

  int retval;

  double rlat, rlng;

  const char* p372_ver;
  const char* p372_compt;
  char outputfile[256];

  NoiseParams noise_p;

  std::tm* ntime;
  std::time_t tm;

  char ntimestr[64];

  rlat = lat * kDegToRad;
  rlng = lng * kDegToRad;

  // Allocate the memory in the noise structure
  retval = AllocateNoiseMemory(&noise_p);
  if (retval != kRtnAllocateP372Ok) {
    return kRtnErrAllocateNoise;
  }

  // Initialize Noise from the P372 library
  InitializeNoise(&noise_p);
  // End Initialize Noise

  // Load the version and compile time of the P372 library
  p372_ver = P372Version();
  p372_compt = P372CompileTime();

  // Get the time to time stamp the output files.
  tm = std::time(nullptr);
  ntime = std::localtime(&tm);
  std::sprintf(ntimestr, "%d/%d/%d - %02d:%02d:%02d", ntime->tm_mday,
               ntime->tm_mon + 1, ntime->tm_year - 100, ntime->tm_hour,
               ntime->tm_min, ntime->tm_sec);

  // Read in the atmospheric coefficients for the particular month.
  // Read the atmospheric coefficients
  retval = ReadFamDud(&noise_p, datafilepath, month);
  if (retval != kRtnReadFamdudOk) {
    return retval;
  }

  noise_p.man_made_noise = mmnoise;

  // Call noise from the P372 library
  retval = Noise(&noise_p, hour, rlng, rlat, freq);
  // check that the input parameters are correct
  if (retval != kRtnNoiseOk) return retval;

  *out = noise_p.fa_a;
  *(out + 1) = noise_p.du_a;
  *(out + 2) = noise_p.dl_a;
  *(out + 3) = noise_p.fa_m;
  *(out + 4) = noise_p.du_m;
  *(out + 5) = noise_p.dl_m;
  *(out + 6) = noise_p.fa_g;
  *(out + 7) = noise_p.du_g;
  *(out + 8) = noise_p.dl_g;
  *(out + 9) = noise_p.fam_t;
  *(out + 10) = noise_p.du_t;
  *(out + 11) = noise_p.dl_t;

  // Check to see if there is a pntflag
  if ((pntflag != kMnNoPrint) && (pntflag != kMnPrintToFile) &&
      (pntflag != kMnPrintToStdOut)) {
    // The caller wants MakeNoise() to be silent and will presumably
    // use the output parameters elsewhere.
    pntflag = kMnNoPrint;
  }

  // Does the caller desirer output?
  if (pntflag == kMnPrintToStdOut) {
    PrintFam(stdout, &noise_p, month, hour, rlng, rlat, freq, ntimestr,
             p372_ver, p372_compt);
  } else if (pntflag == kMnPrintToFile) {
    std::sprintf(outputfile, "MakeNoiseOut.txt");
    fp = std::fopen(outputfile, "w");
    if (fp == nullptr) {
      std::printf("heliohop-noise: Error: Can't open output file %s (%s)\n",
                  outputfile, std::strerror(errno));
      return kRtnErrMnCantOpenFile;
    }
    std::printf("MakeNoise: Writing output file %s\n", outputfile);
    PrintFam(fp, &noise_p, month, hour, rlng, rlat, freq, ntimestr, p372_ver,
             p372_compt);
    std::fclose(fp);
  }

  return kRtnMakeNoiseOk;
}

static void PrintFam(std::FILE* fp, NoiseParams* noise_p, int month, int hour,
                     double rlng, double rlat, double freq, char* ntimestr,
                     const char* p372_ver, const char* p372_compt) {
  const char* monthnames[] = {"JANUARY ",  "FEBRUARY", "MARCH",    "APRIL",
                              "MAY",       "JUNE",     "JULY",     "AUGUST",
                              "SEPTEMBER", "OCTOBER",  "NOVEMBER", "DECEMBER"};

  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp, "\tITU-R Study Group 3: Radiowave Propagation\n");
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp, "\tAnalysis: %s\n", ntimestr);
  std::fprintf(fp, "\tP372 Version:      %s\n", p372_ver);
  std::fprintf(fp, "\tP372 Compile Time: %s\n", p372_compt);
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp, "\n");
  std::fprintf(fp, "\t%s : %d (UTC) (1 to 24)\n", monthnames[month], hour + 1);
  std::fprintf(fp, "\t%5.4f (deg lat) %5.4f (deg long)\n", rlat * kRadToDeg,
               rlng * kRadToDeg);
  std::fprintf(fp, "\t%5.3f (MHz)\n", freq);
  std::fprintf(fp, "\n");
  std::fprintf(fp, "\t[FaA]  Noise Component (Atmospheric): %5.3f\n",
               noise_p->fa_a);
  std::fprintf(fp, "\t[DuA]  Upper Decile    (Atmospheric): %5.3f\n",
               noise_p->du_a);
  std::fprintf(fp, "\t[DlA]  Upper Decile    (Atmospheric): %5.3f\n",
               noise_p->dl_a);
  std::fprintf(fp, "\t[FaM]  Noise Component    (Man-Made): %5.3f\n",
               noise_p->fa_m);
  std::fprintf(fp, "\t[DuM]  Upper Decile       (Man-Made): %5.3f\n",
               noise_p->du_m);
  std::fprintf(fp, "\t[DlM]  Lower Decile       (Man-Made): %5.3f\n",
               noise_p->dl_m);
  std::fprintf(fp, "\t[FaG]  Noise Component    (Galactic): %5.3f\n",
               noise_p->fa_g);
  std::fprintf(fp, "\t[DuG]  Upper Decile       (Galactic): %5.3f\n",
               noise_p->du_g);
  std::fprintf(fp, "\t[DlG]  Lower Decile       (Galactic): %5.3f\n",
               noise_p->dl_g);
  std::fprintf(fp, "\t[FamT] Noise                 (Total): %5.3f\n",
               noise_p->fam_t);
  std::fprintf(fp, "\t[DuT]  Upper Decile          (Total): %5.3f\n",
               noise_p->du_t);
  std::fprintf(fp, "\t[DlT]  Lower Decile          (Total): %5.3f\n",
               noise_p->dl_t);
  std::fprintf(fp, "\n");
  std::fprintf(fp,
               "**********************************************************\n");

  return;
}
