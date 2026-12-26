#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "common.h"
#include "iturhfprop.h"
#include "p533.h"

#define DBLFIELD "% 7.2lf"
#define DBLFIELD1 "% 9.4lf"
#define DBLFIELD2 "% 9.2lf"
#define DBLFIELD3 "% 9.3lf"
#define STRFIELD "%5s"

#define RFC4180_DBLFIELD "%.2lf"
#define RFC4180_DBLFIELD1 "%.4lf"
#define RFC4180_DBLFIELD2 "%.2lf"
#define RFC4180_STRFIELD "%s"

constexpr int kPrintRfc4180Header = 3;
constexpr int kPrintRfc4180Data = 2;
constexpr int kPrintHeader = 1;
constexpr int kPrintData = 0;

static void PrintHeader(const PathData& path, const ITURHFProp& iturhfp);
static void PrintRecord(const PathData& path, const ITURHFProp& iturhfp,
                        int printhr);
static void PrintLastRecord(const PathData& path, const ITURHFProp& iturhfp);
static char EW(double lng);
static char NS(double lat);
static void PrintD(const PathData& path, int option, int* col);
static void PrintDmax(const PathData& path, int option, int* col);
static void PrintEle(const PathData& path, int option, int* col);
static void PrintBmuf(const PathData& path, int option, int* col);
static void PrintBmufDeciles(const PathData& path, int option, int* col);
static void PrintOpmuf(const PathData& path, int option, int* col);
static void PrintOpmufDeciles(const PathData& path, int option, int* col);
static void PrintN0F2(const PathData& path, int option, int* col);
static void PrintN0E(const PathData& path, int option, int* col);
static void PrintE(const PathData& path, int option, int* col);
static void PrintPr(const PathData& path, int option, int* col);
static void PrintGrw(const PathData& path, int option, int* col);
static void PrintNoiseSources(const PathData& path, int option, int* col);
static void PrintNoiseSourceDeciles(const PathData& path, int option, int* col);
static void PrintNoiseTotalDeciles(const PathData& path, int option, int* col);
static void PrintNoiseTotal(const PathData& path, int option, int* col);
static void PrintSnr(const PathData& path, int option, int* col);
static void PrintSnrDeciles(const PathData& path, int option, int* col);
static void PrintSnrxx(const PathData& path, int option, int* col);
static void PrintSirDeciles(const PathData& path, int option, int* col);
static void PrintSir(const PathData& path, int option, int* col);
static void PrintRsn(const PathData& path, int option, int* col);
static void PrintBcr(const PathData& path, int option, int* col);
static void PrintOcr(const PathData& path, int option, int* col);
static void PrintOcrs(const PathData& path, int option, int* col);
static void PrintMir(const PathData& path, int option, int* col);
static void PrintDominantMode(const PathData& path, int option, int* col);
static void PrintRxLocation(const PathData& path, int option, int* col);
static void PrintEsl(const PathData& path, int option, int* col);
static void PrintLong(const PathData& path, int option, int* col);

static const char* months[] = {"January",   "February", "March",    "April",
                               "May",       "June",     "July",     "August",
                               "September", "October",  "November", "December"};
static char outstr[256] = "";
static std::FILE* fp;       // Temp file pointer for readability
static bool header = true;  // The first time you enter this routine the head
                            // will need to be printed.

// Report() Prints a report of the format specified by the variable
// iturhfp.rpt_file_format The report that is generated is a comma separated
// value (CSV) file. Setting the value of iturhfp.rpt_file_format before this
// routine is called will allow for the custom output of the CSV file. The
// options to set the variable iturhfp.rpt_file_format are in iturhfprop.h
// under the heading "Report output options".
//
//     INPUT
//       PathData path
//       ITURHFProp iturhfp
//
//     OUTPUT
//       Printed data to the file named
//       RPTddmmyy-hhnnss.txt - where the report file is time stamped as
//         follows:
//         dd = day
//         mm = month
//         yy = year
//         hh = hour
//         nn = minute
//         ss = seconds
void Report(const PathData& path, const ITURHFProp& iturhfp) {
  // For readability set the local global file pointer.
  fp = iturhfp.rptfp;

  // Determine if the user wants the header printed
  if (iturhfp.header) {
    if (header) {
      // Only print out the header one time.
      header = false;

      // First output
      // Write the header to the report file.
      PrintHeader(path, iturhfp);
      PrintRecord(path, iturhfp, kPrintHeader);
      // If there is only one line to be printed in the output than the first
      // record is the last record
      if ((iturhfp.ihr == iturhfp.ihrend - 1) &&
          (iturhfp.ifrq == iturhfp.ifrqend - 1) &&
          (iturhfp.ilng == iturhfp.ilngend - 1) &&
          (iturhfp.imnth == iturhfp.imnthend - 1) &&
          (iturhfp.ilat == iturhfp.ilatend - 1)) {
        // Last record of the report
        PrintLastRecord(path, iturhfp);
      } else {
        PrintRecord(path, iturhfp, kPrintData);
      }
    } else if ((iturhfp.ihr == iturhfp.ihrend - 1) &&
               (iturhfp.ifrq == iturhfp.ifrqend - 1) &&
               (iturhfp.ilng == iturhfp.ilngend - 1) &&
               (iturhfp.imnth == iturhfp.imnthend - 1) &&
               (iturhfp.ilat == iturhfp.ilatend - 1)) {
      // Last record of the report
      PrintLastRecord(path, iturhfp);
    } else {  // Middle of the report
      PrintRecord(path, iturhfp, kPrintData);
    }
  } else if (!iturhfp.header) {
    if (iturhfp.csv_rfc4180) {
      if (header) {
        PrintRecord(path, iturhfp, kPrintRfc4180Header);
        header = false;
      }
      PrintRecord(path, iturhfp, kPrintRfc4180Data);
    } else {
      PrintRecord(path, iturhfp, kPrintData);
    }
  }

  return;
}

static void PrintRecord(const PathData& path, const ITURHFProp& iturhfp,
                        int option) {
  int col;

  col = 3;

  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column 01: Month\n");
      std::fprintf(fp, "Column 02: Hour\n");
      std::fprintf(fp, "Column 03: Frequency (MHz)\n");
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, "month,hour,frequency");
      break;
    case kPrintData:
      // Each record will require the month, hour, and frequency
      // Month
      std::fprintf(fp, "%02d", path.month + 1);
      std::fprintf(fp, ",");
      // Hour
      std::fprintf(fp, " %02d", path.hour + 1);
      std::fprintf(fp, ",");
      // Frequency
      std::fprintf(fp, DBLFIELD3, path.frequency);
      break;
    case kPrintRfc4180Data:
      // Each record will require the month, hour, and frequency
      // Month
      std::fprintf(fp, "%d,%d,", path.month + 1, path.hour + 1);
      std::fprintf(fp, RFC4180_DBLFIELD, path.frequency);
      break;
  }

  if ((iturhfp.rpt_file_format & kRptRxLocation) == kRptRxLocation) {
    PrintRxLocation(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptD) == kRptD) {
    PrintD(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptDmax) == kRptDmax) {
    PrintDmax(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptEle) == kRptEle) {
    PrintEle(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptBmuf) == kRptBmuf) {
    PrintBmuf(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptBmufd) == kRptBmufd) {
    PrintBmufDeciles(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptOpmuf) == kRptOpmuf) {
    PrintOpmuf(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptOpmufd) == kRptOpmufd) {
    PrintOpmufDeciles(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptN0F2) == kRptN0F2) {
    PrintN0F2(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptN0E) == kRptN0E) {
    PrintN0E(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptE) == kRptE) {
    PrintE(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptPr) == kRptPr) {
    PrintPr(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptGrw) == kRptGrw) {
    PrintGrw(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptNoiseSources) == kRptNoiseSources) {
    PrintNoiseSources(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptNoiseSourcesd) == kRptNoiseSourcesd) {
    PrintNoiseSourceDeciles(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptNoiseTotald) == kRptNoiseTotald) {
    PrintNoiseTotalDeciles(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptNoiseTotal) == kRptNoiseTotal) {
    PrintNoiseTotal(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptSnr) == kRptSnr) {
    PrintSnr(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptSnrd) == kRptSnrd) {
    PrintSnrDeciles(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptSnrxx) == kRptSnrxx) {
    PrintSnrxx(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptSir) == kRptSir) {
    PrintSir(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptSird) == kRptSird) {
    PrintSirDeciles(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptRsn) == kRptRsn) {
    PrintRsn(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptBcr) == kRptBcr) {
    PrintBcr(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptOcr) == kRptOcr) {
    PrintOcr(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptOcrs) == kRptOcrs) {
    PrintOcrs(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptMir) == kRptMir) {
    PrintMir(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptDomMode) == kRptDomMode) {
    PrintDominantMode(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptEsl) == kRptEsl) {
    PrintEsl(path, option, &col);
  }
  if ((iturhfp.rpt_file_format & kRptLong) == kRptLong) {
    PrintLong(path, option, &col);
  }

  // If the data format header is being printed, put the tail on.
  if (option == kPrintHeader) {
    std::fprintf(fp, "\n");
    std::fprintf(fp,
                 "************************** End Data Format "
                 "********************************\n");
    std::fprintf(fp, "\n");
    std::fprintf(fp,
                 "************************ Calculated Parameters "
                 "****************************\n");
    std::fprintf(fp, "\n");
  } else {
    // End of output record line
    std::fprintf(fp, "\n");
  }

  return;
}

static void PrintHeader(const PathData& path, const ITURHFProp& iturhfp) {
  PrintITUHeader(iturhfp.rptfp, std::asctime(iturhfp.time), iturhfp.p533_ver,
                 path.p372_ver);

  std::fprintf(fp,
               "***************************** P533 Input Parameters "
               "****************************\n");
  std::fprintf(fp, "\n");
  std::fprintf(fp, "\t%s\n", path.name);
  std::fprintf(fp, "\tYear          : %d\n", path.year);
  std::fprintf(fp, "\tMonth         : %s\n", months[path.month]);
  std::fprintf(fp, "\tHour          : %d (hour UTC)\n", path.hour + 1);
  std::fprintf(fp, "\tSSN (R12)     : %d\n", path.ssn);
  std::fprintf(fp, "\tDistance      : %lf (km)\n", path.distance);
  std::fprintf(fp, "\tdmax          : %lf (km)\n", path.dmax);
  std::fprintf(fp, "\tTx power      : %lf\n", path.txpower);
  std::fprintf(fp, "\tTx Location     %s\n", path.txname);
  std::fprintf(fp, "\tTx latitude   : %10.6lf %c\n",
               std::fabs(path.l_tx.lat * kRadToDeg), NS(path.l_tx.lat));
  std::fprintf(fp, "\tTx longitude  : %10.6lf %c\n",
               std::fabs(path.l_tx.lng * kRadToDeg), EW(path.l_tx.lng));
  std::fprintf(fp, "\tRx Location     %s\n", path.rxname);
  std::fprintf(fp, "\tRx latitude   : %10.6lf %c\n",
               std::fabs(path.l_rx.lat * kRadToDeg), NS(path.l_rx.lat));
  std::fprintf(fp, "\tRx longitude  : %10.6lf %c\n",
               std::fabs(path.l_rx.lng * kRadToDeg), EW(path.l_rx.lng));
  std::fprintf(fp, "\tlocal time Rx : %d (hour UTC)\n",
               static_cast<int>(std::fmod(
                   (path.hour + 1 +
                    static_cast<int>(path.l_rx.lng / (15.0 * kDegToRad))) +
                       24,
                   24.0)));
  std::fprintf(fp, "\tlocal time Tx : %d (hour UTC)\n",
               static_cast<int>(std::fmod(
                   (path.hour + 1 +
                    static_cast<int>(path.l_tx.lng / (15.0 * kDegToRad))) +
                       24,
                   24.0)));
  std::fprintf(fp, "\tFrequency     : %lf\n", path.frequency);
  std::fprintf(fp, "\tBandwidth     : %lf\n", path.bw);

  if (path.modulation == kAnalog) {
    std::strcpy(outstr, "ANALOG");
    std::fprintf(fp, "\tModulation : %s\n", outstr);
  } else {
    std::strcpy(outstr, "DIGITAL");
    std::fprintf(fp, "\tModulation : %s\n", outstr);
  }

  std::fprintf(fp, "\tRequired signal-to-noise ratio : %lf\n", path.snrr);
  std::fprintf(fp, "\tRequired %% of month signal-to-noise ratio : % d\n",
               path.snrxxp);
  std::fprintf(fp, "\tRequired signal-to-interference ratio : %lf\n",
               path.sirr);

  if (path.noise_p.man_made_noise == kCity) {
    std::strcpy(outstr, "CITY");
    std::fprintf(fp, "\tMan-made noise : %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kResidential) {
    std::strcpy(outstr, "RESIDENTIAL");
    std::fprintf(fp, "\tMan-made noise : %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kRural) {
    std::strcpy(outstr, "RURAL");
    std::fprintf(fp, "\tMan-made noise : %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kQuietRural) {
    std::strcpy(outstr, "QUIETRURAL");
    std::fprintf(fp, "\tMan-made noise : %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kNoisy) {
    std::strcpy(outstr, "NOISY");
    std::fprintf(fp, "\tMan-made noise : %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kQuiet) {
    std::strcpy(outstr, "QUIET");
    std::fprintf(fp, "\tMan-made noise : %s\n", outstr);
  } else {
    std::fprintf(fp, "\tMan-made noise : %lf (dB)\n",
                 path.noise_p.man_made_noise);
  }

  if (path.modulation == kDigital) {
    std::fprintf(fp, "\tFrequency dispersion for simple BCR (F0) : %lf\n",
                 path.f0);  // Frequency dispersion at a level -10 dB relative
                            // to the peak signal amplitude
    std::fprintf(fp, "\tTime spread for simple BCR (T0) : %lf\n", path.t0);
    std::fprintf(fp, "\tRequired Amplitude ratio (A) : %lf\n", path.a);
    std::fprintf(fp, "\tTime window (usec) : %lf\n", path.tw);
    std::fprintf(fp, "\tFrequency window (Hz) : %lf\n", path.fw);
  }

  if (iturhfp.antenna_orientation == kPointAtEachOther) {
    std::fprintf(fp,
                 "\tAntenna configuration : Transmitter main beam to receiver "
                 "main beam\n");
  } else if (iturhfp.antenna_orientation == kManual) {
    std::fprintf(fp, "\tAntenna configuration : User determined\n");
  } else {
    std::fprintf(fp, "\tAntenna configuration : UNKNOWN\n");
  }

  if (path.sorl == kShortPath) {
    std::strcpy(outstr, "SHORTPATH");
  } else if (path.sorl == kLongPath) {
    std::strcpy(outstr, "LONGPATH");
  } else {
    std::strcpy(outstr, "ERROR");
  }
  std::fprintf(fp, "\tPath Direction : %s\n", outstr);

  std::fprintf(fp, "\tTransmit antenna               %.40s\n", path.a_tx.name);
  std::fprintf(fp, "\tTransmit antenna bearing     : %lf\n",
               iturhfp.tx_bearing * kRadToDeg);
  std::fprintf(fp, "\tTransmit antenna gain offset : %lf\n", iturhfp.tx_gos);
  std::fprintf(fp, "\tReceive antenna                %.40s\n", path.a_rx.name);
  std::fprintf(fp, "\tReceive antenna bearing      : %lf\n",
               iturhfp.rx_bearing * kRadToDeg);
  std::fprintf(fp, "\tReceive antenna gain offset  : %lf\n", iturhfp.rx_gos);

  std::fprintf(fp, "\n");
  std::fprintf(fp,
               "************************ End P533 Input Parameters "
               "*****************************\n");
  std::fprintf(fp, "\n");
  std::fprintf(fp,
               "************************** ITURHFP Input Parameters "
               "*****************************\n");
  std::fprintf(fp, "\n");
  std::fprintf(fp, "\tUpper left (North West) latitude   : %10.6lf %c\n",
               std::fabs(iturhfp.l_ul.lat * kRadToDeg),
               NS(iturhfp.l_ul.lat * kRadToDeg));
  std::fprintf(fp, "\tUpper left (North West) longitude  : %10.6lf %c\n",
               std::fabs(iturhfp.l_ul.lng * kRadToDeg),
               EW(iturhfp.l_ul.lng * kRadToDeg));
  std::fprintf(fp, "\tLower right (South East) latitude  : %10.6lf %c\n",
               std::fabs(iturhfp.l_lr.lat * kRadToDeg),
               NS(iturhfp.l_lr.lat * kRadToDeg));
  std::fprintf(fp, "\tLower right (South East) longitude : %10.6lf %c\n",
               std::fabs(iturhfp.l_lr.lng * kRadToDeg),
               EW(iturhfp.l_lr.lng * kRadToDeg));
  std::fprintf(fp, "\tNumber of frequencies : %d\n", iturhfp.ifrqend);
  std::fprintf(fp, "\tNumber of hours       : %d\n", iturhfp.ihrend);
  std::fprintf(fp, "\tNumber of months      : %d\n", iturhfp.imnthend);
  std::fprintf(fp, "\tLatitude increment    : %lf (deg)\n",
               iturhfp.latinc * kRadToDeg);
  std::fprintf(fp, "\tLongitude increment   : %lf (deg)\n",
               iturhfp.lnginc * kRadToDeg);
  std::fprintf(fp, "\n");
  std::fprintf(fp,
               "************************** ITURHFP Input Parameters "
               "*****************************\n");
  std::fprintf(fp, "\n");
  std::fprintf(fp,
               "******************************** Data Format "
               "***********************************\n");
  std::fprintf(fp, "\n");

  return;
}

static void PrintLastRecord(const PathData& path, const ITURHFProp& iturhfp) {
  PrintRecord(path, iturhfp, kPrintData);

  std::fprintf(fp, "\n");
  std::fprintf(fp,
               "**************************End Calculated Parameters "
               "***********************\n\n");

  return;
}

static void PrintD(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: D - Path distance (km)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",distance");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD2, path.distance);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD2, path.distance);
      break;
  }
  return;
}

static void PrintDmax(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: dmax - Path maximum hop distance (km)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: ptick - Slant Path distance (km)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",dmax,ptick");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.dmax);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD2, path.ptick);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.dmax);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD2, path.ptick);
      break;
  }
  return;
}

static void PrintEle(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: ele - Path minimum Rx elevation angle (deg)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",ele");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.ele * kRadToDeg);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.ele * kRadToDeg);
      break;
  }
  return;
}

static void PrintBmuf(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: BMUF - Path basic MUF (MHz)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",BMUF");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.bmuf);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.bmuf);
      break;
  }
  return;
}

static void PrintBmufDeciles(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: MUF50 - 50%% Path basic MUF (MHz)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: MUF90 - 90%% Path basic MUF (MHz)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: MUF10 - 10%% Path basic MUF (MHz)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",MUF50,MUF90,MUF10");
      *col = *col + 3;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.muf50);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.muf90);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.muf10);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.muf50);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.muf90);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.muf10);
      break;
  }

  return;
}

static void PrintOpmuf(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: OPMUF - Operation MUF (MHz)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",OPMUF");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.opmuf);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.opmuf);
      break;
  }

  return;
}

static void PrintOpmufDeciles(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: OPMUF90 - 90%% Operation MUF (MHz)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: OPMUF10 - 10%% Operation MUF (MHz)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",OPMUF90,OPMUF10");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.opmuf90);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.opmuf10);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.opmuf90);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.opmuf10);
      break;
  }
  return;
}

static void PrintN0F2(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: Lowest order mode for the F2 layer\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",n0_F2");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      if (path.n0_f2 != kNoLowestMode) {
        std::sprintf(outstr, "  %1dF2 ", path.n0_f2 + 1);
      } else {
        std::sprintf(outstr, " NONE ");
      }
      std::fprintf(fp, STRFIELD, outstr);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      if (path.n0_f2 != kNoLowestMode) {
        std::sprintf(outstr, "%dF2", path.n0_f2 + 1);
      } else {
        std::sprintf(outstr, "NONE");
      }
      std::fprintf(fp, RFC4180_STRFIELD, outstr);
      break;
  }
  return;
}

static void PrintN0E(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: Lowest order mode for the E layer\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",n0_E");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      if (path.n0_e != kNoLowestMode) {
        std::sprintf(outstr, "   %1dE ", path.n0_e + 1);
      } else {
        std::sprintf(outstr, " NONE ");
      }
      std::fprintf(fp, STRFIELD, outstr);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      if (path.n0_e != kNoLowestMode) {
        std::sprintf(outstr, "%dE", path.n0_e + 1);
      } else {
        std::sprintf(outstr, "NONE");
      }
      std::fprintf(fp, RFC4180_STRFIELD, outstr);
      break;
  }
  return;
}

static void PrintE(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: E - Path Field Strength (dB(1uV/m))\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",Ep");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.ep);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.ep);
      break;
  }
  return;
}

static void PrintGrw(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: Grw - Receive Antenna Gain (dbi)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",Grw");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.grw);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.grw);
      break;
  }
  return;
}

static void PrintPr(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: Pr - Median receiver power (dB)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",PR");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.pr);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.pr);
      break;
  }
  return;
}

static void PrintNoiseSources(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: FaA - Atmospheric noise (dB)\n", ++*col);
      std::fprintf(fp, "Column %02d: FaM - Man-made noise (dB)\n", ++*col);
      std::fprintf(fp, "Column %02d: FaG - Galactic noise (dB)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",FaA,FaM,FaG");
      *col = *col + 3;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.fa_a);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.fa_m);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.fa_g);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.fa_a);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.fa_m);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.fa_g);
      break;
  }
  return;
}

static void PrintNoiseSourceDeciles(const PathData& path, int option,
                                    int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: DuA - Upper decile deviation of atmospheric "
                   "noise (dB)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: DlA - Lower decile deviation of atmospheric "
                   "noise (dB)\n",
                   ++*col);
      std::fprintf(
          fp,
          "Column %02d: DuM - Upper decile deviation of man-made noise (dB)\n",
          ++*col);
      std::fprintf(
          fp,
          "Column %02d: DlM - Lower decile deviation of man-made noise (dB)\n",
          ++*col);
      std::fprintf(fp,
                   "Column %02d: DuG - Upper decile deviation of atmospheric "
                   "noise (dB)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: DlG - Lower decile deviation of atmospheric "
                   "noise (dB)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",DuA,DlA,DuM,DlM,DuG,DlG");
      *col = *col + 6;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.du_a);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.dl_a);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.du_m);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.dl_m);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.du_g);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.dl_g);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.du_a);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.dl_a);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.du_m);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.dl_m);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.du_g);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.dl_g);
      break;
  }
  return;
}

static void PrintNoiseTotalDeciles(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(
          fp, "Column %02d: DuT - Upper decile deviation of total noise (dB)\n",
          ++*col);
      std::fprintf(
          fp, "Column %02d: DlT - Lower decile deviation of total noise (dB)\n",
          ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",DuT,DlT");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.du_t);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.dl_t);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.du_t);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.dl_t);
      break;
  }
  return;
}

static void PrintNoiseTotal(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: FamT - Total noise (dB)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",FamT");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.noise_p.fam_t);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.noise_p.fam_t);
      break;
  }
  return;
}

static void PrintSnr(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: SNR - Median signal-to-noise ratio (dB)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",SNR");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.snr);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.snr);
      break;
  }
  return;
}

static void PrintSnrDeciles(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: DuSN - Upper decile deviation of "
                   "signal-to-noise ratio (dB)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: DlSN - Lower decile deviation of "
                   "signal-to-noise ratio (dB)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",DuSN,DlSN");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.du_sn);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.dl_sn);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.du_sn);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.dl_sn);
      break;
  }
  return;
}

static void PrintSnrxx(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(
          fp, "Column %02d: SNRXXp - Signal-to-noise ratio at %0d%% of month\n",
          ++*col, path.snrxxp);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",SNRXXp");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.snrxx);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.snrxx);
      break;
  }
  return;
}

static void PrintSir(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: SIR - Signal-to-interference ratio (dB)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",SIR");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.sir);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.sir);
      break;
  }
  return;
}

static void PrintSirDeciles(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: DuSI - Upper decile deviation of "
                   "signal-to-interference ratio (dB)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: DlSI - Lower decile deviation of "
                   "signal-to-interference ratio (dB)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",DuSI,DlSI");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.du_si);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.dl_si);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.du_si);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.dl_si);
      break;
  }
  return;
}

static void PrintRsn(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: RSN - Probability that the required SNR is "
                   "achieved (%%)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: RT - Probability that the required time "
                   "spread T0 is not exceeded (%%)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: RF - Probability that the required frequency "
                   "spread f0 is not exceeded (%%)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",RSN,RT,RF");
      *col = *col + 3;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.rsn);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.rt);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.rf);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.rsn);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.rt);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.rf);
      break;
  }
  return;
}

static void PrintBcr(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: BCR - Basic circuit reliability (%%)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",BCR");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.bcr);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.bcr);
      break;
  }
  return;
}

static void PrintOcr(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: OCR - Overall circuit reliability not "
                   "considering scattering (%%)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",OCR");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.ocr);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.ocr);
      break;
  }
  return;
}

static void PrintOcrs(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp,
                   "Column %02d: OCRs - Overall circuit reliability "
                   "considering scattering (%%)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: Probocc - Probability of scattering (%%)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",OCRs,probocc");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.ocrs);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.probocc);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.ocrs);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.probocc);
      break;
  }
  return;
}

static void PrintMir(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: MIR - Multimode Interference (%%)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",MIR");
      ++*col;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD, path.mir);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD, path.mir);
      break;
  }
  return;
}

static void PrintRxLocation(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: Receiver latitude (deg)\n", ++*col);
      std::fprintf(fp, "Column %02d: Receiver longitude (deg)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",rxlat,rxlng");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.l_rx.lat * kRadToDeg);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.l_rx.lng * kRadToDeg);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.l_rx.lat * kRadToDeg);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.l_rx.lng * kRadToDeg);
      break;
  }
  return;
}

static void PrintEsl(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(
          fp,
          "Column %02d: Short Path (<=7000 km) Field Strength (dB(1uV/m))\n",
          ++*col);
      std::fprintf(
          fp, "Column %02d: Long Path (>9000km) Field Strength (dB(1uV/m))\n",
          ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",Es,El");
      *col = *col + 2;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.es);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.el);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.es);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.el);
      break;
  }
  return;
}

static void PrintLong(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(
          fp,
          "Column %02d: Free-space Field Strength 3 MW e.i.r.p. (dB(1uV/m)\n",
          ++*col);
      std::fprintf(fp,
                   "Column %02d: Increased Long Distance Field Strength due to "
                   "Focusing (dB)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: \"Not otherwise included loss\" (dB)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Upper Reference Frequency (MHz)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Lower Reference Frequency (MHz)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Correction Factor at T + d0/2\n", ++*col);
      std::fprintf(fp, "Column %02d: Correction Factor at R - d0/2\n", ++*col);
      std::fprintf(fp, "Column %02d: Max Antenna Gain G_tl (0 - 8 deg)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Max Antenna Gain G_rw (0 - 8 deg)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Mean gyrofrequency\n", ++*col);
      std::fprintf(fp, "Column %02d: Scale factor f(f ,fL, fM, fH)\n", ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(fp, ",E0,Gap,Ly,fM,fL,K0,K1,Gtl,Grw,fH,Fscale");
      *col = *col + 11;
      break;
    case kPrintData:
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.e0);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.gap);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.ly);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.fm);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.fl);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.k[0]);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.k[1]);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.gtl);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.grw);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.fh);
      std::fprintf(fp, ",");
      std::fprintf(fp, DBLFIELD1, path.f);
      break;
    case kPrintRfc4180Data:
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.e0);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.gap);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.ly);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.fm);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.fl);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.k[0]);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.k[1]);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.gtl);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.grw);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.fh);
      std::fprintf(fp, ",");
      std::fprintf(fp, RFC4180_DBLFIELD1, path.f);
      break;
  }
  return;
}

static void PrintDominantMode(const PathData& path, int option, int* col) {
  switch (option) {
    case kPrintHeader:
      std::fprintf(fp, "Column %02d: Dominant mode\n", ++*col);
      std::fprintf(fp, "Column %02d: Dominant mode - Elevation angle (deg)\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Dominant mode - Delay (mS)\n", ++*col);
      std::fprintf(fp, "Column %02d: Dominant mode - Loss (dB)\n", ++*col);
      std::fprintf(
          fp, "Column %02d: Dominant mode - Propagation probability (%%)\n",
          ++*col);
      std::fprintf(fp, "Column %02d: Dominant mode - Virtual height (km)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: Dominant mode - Median received power (dB)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: Dominant mode - Receiver Antenna Gain (dBi)\n",
                   ++*col);
      std::fprintf(fp,
                   "Column %02d: Dominant mode - Field Strength (dB(1uV/m))\n",
                   ++*col);
      std::fprintf(fp, "Column %02d: Dominant mode - Basic MUF (MHz)\n",
                   ++*col);
      break;
    case kPrintRfc4180Header:
      std::fprintf(
          fp, ",DMidx,DMele,DMtau,DMLb,DMFprob,DMhr,DMPrw,DMGrw,DMEw,DMBMUF");
      *col = *col + 10;
      break;
    case kPrintData:
      if (path.dm_idx < kMaxEmds) {  // E mode dominant
        std::sprintf(outstr, "   %1dE ", path.dm_idx + 1);
      } else if ((path.dm_idx >= kMaxEmds) &&
                 (path.dm_idx <= kMaxMds)) {  // F2 mode dominant
        std::sprintf(outstr, "  %1dF2 ", path.dm_idx - 2);
      } else {  // There is no dominant mode
        std::sprintf(outstr, " NONE ");
      }

      if (path.dm_idx <= kMaxMds) {
        std::fprintf(fp, ",");
        std::fprintf(fp, STRFIELD, outstr);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->ele * kRadToDeg);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->tau);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->lb);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->fprob);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->hr);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->prw);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->grw);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->ew);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, path.dm_ptr->bmuf);
      } else {
        std::fprintf(fp, ",");
        std::fprintf(fp, STRFIELD, outstr);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, DBLFIELD, 0.0);
      }
      break;
    case kPrintRfc4180Data:
      if (path.dm_idx < kMaxEmds) {  // E mode dominant
        std::sprintf(outstr, "%dE", path.dm_idx + 1);
      } else if ((path.dm_idx >= kMaxEmds) &&
                 (path.dm_idx <= kMaxMds)) {  // F2 mode dominant
        std::sprintf(outstr, "%dF2", path.dm_idx - 2);
      } else {  // There is no dominant mode
        std::sprintf(outstr, "NONE");
      }

      if (path.dm_idx <= kMaxMds) {
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_STRFIELD, outstr);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->ele * kRadToDeg);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->tau);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->lb);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->fprob);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->hr);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->prw);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->grw);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->ew);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, path.dm_ptr->bmuf);
      } else {
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_STRFIELD, outstr);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
        std::fprintf(fp, ",");
        std::fprintf(fp, RFC4180_DBLFIELD, 0.0);
      }
      break;
  }

  return;
}

static char EW(double lng) {
  if (lng < 0.0)
    return 'W';
  else if (lng > 0.0)
    return 'E';
  else
    return '=';
}

static char NS(double lat) {
  if (lat < 0.0)
    return 'S';
  else if (lat > 0.0)
    return 'N';
  else
    return '=';
}
