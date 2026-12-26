#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "iturhfprop.h"
#include "p533.h"

static void SubstringBetween(char instr[256], char searchchar, char* outstr);
static unsigned long OutputOption(char optstr[256]);
static void InitializeInput(ITURHFProp* iturhfp, PathData* path);

int ReadInputConfiguration(char in_file_path[256], ITURHFProp* iturhfp,
                           PathData* path) {
  // This program reads data from a file and calls RunITURHFProp().
  // All inputs are in degrees.

  int i;
  int retval;

  char line[256];
  char instr[256];
  char optstr[256];

  std::FILE* fp;

  // Open the file that is specified on the command line.
  fp = std::fopen(in_file_path, "r");
  if (fp == nullptr) {
    std::printf("ReadingInputConfiguration: ERROR Can't find input file - %s\n",
                in_file_path);
    std::printf("Press Enter...");
    std::getchar();
    return kRtnErrNoInputFile;
  }

  // Initailize the input values in the structure PathData path and
  // structure ITURHFProp iturhfp to default values.
  InitializeInput(iturhfp, path);

  // Read the first line of the file.
  std::fgets(line, 256, fp);
  while (!std::feof(fp)) {
    // Check if the line is a comment or blank.
    if (((line[0] == '/') && (line[1] == '/')) ||
        ((line[0] == ' ') && (line[1] == ' '))) {
      // Ignore line
    } else {  // Valid line
      // Check for the reserved words
      if (std::strncmp("PathName", line, 8) == 0) {  // char 8 is a space
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', path->name);
      }
      if (std::strncmp("TXGOS", line, 5) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->tx_gos);
      }
      if (std::strncmp("RXGOS", line, 5) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->rx_gos);
      }
      if (std::strncmp("AntennaOrientation", line, 18) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', instr);
        if (std::strcmp(instr, "TX2RX") == 0) {
          iturhfp->antenna_orientation = kPointAtEachOther;
        } else if ((std::strcmp(instr, "ARBITRARY") == 0) ||
                   (std::strcmp(instr, "MANUAL") == 0)) {
          iturhfp->antenna_orientation = kManual;
        }
      }
      if (std::strncmp("TXBearing", line, 5) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->tx_bearing);
        iturhfp->tx_bearing = iturhfp->tx_bearing * kDegToRad;
      }
      if (std::strncmp("RXBearing", line, 5) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->rx_bearing);
        iturhfp->rx_bearing = iturhfp->rx_bearing * kDegToRad;
      }
      if (std::strncmp("PathTXName", line, 10) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', path->txname);
      }
      if (std::strncmp("Path.L_tx.lat", line, 13) == 0) {
        std::sscanf(line, "%*s %lf", &path->l_tx.lat);
        path->l_tx.lat = path->l_tx.lat * kDegToRad;
      }
      if (std::strncmp("Path.L_tx.lng", line, 13) == 0) {
        std::sscanf(line, "%*s %lf", &path->l_tx.lng);
        path->l_tx.lng = path->l_tx.lng * kDegToRad;
      }
      if (std::strncmp("TXAntFilePath", line, 13) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', iturhfp->tx_ant_file_path);
      }
      if (std::strncmp("PathRXName", line, 10) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', path->rxname);
      }
      if (std::strncmp("Path.L_rx.lat", line, 13) == 0) {
        std::sscanf(line, "%*s %lf", &path->l_rx.lat);
        path->l_rx.lat = path->l_rx.lat * kDegToRad;
      }
      if (std::strncmp("Path.L_rx.lng", line, 13) == 0) {
        std::sscanf(line, "%*s %lf", &path->l_rx.lng);
        path->l_rx.lng = path->l_rx.lng * kDegToRad;
      }
      if (std::strncmp("RXAntFilePath", line, 13) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', iturhfp->rx_ant_file_path);
      }
      if (std::strncmp("Path.year", line, 9) == 0) {
        std::sscanf(line, "%*s %d", &path->year);
      }
      if (std::strncmp("Path.month", line, 10) == 0) {
        std::sscanf(line, "%*s %[^/\n]", instr);
        // If this contains no commas, then it is a single month.
        if (std::strchr(instr, ',') == nullptr) {
          std::sscanf(line, "%*s %d", &iturhfp->months[0]);
          iturhfp->months[0] -= 1;
        } else {
          char instr2[256];
          char* buf[2];
          int count = 0;
          buf[0] = instr;
          buf[1] = instr2;
          i = 0;
          retval = 2;
          while ((std::strlen(buf[count]) != 0) && (buf[count][0] != '/') &&
                 (retval == 2)) {
            retval = std::sscanf(buf[count], "%d, %[0-9 ,]",
                                 &iturhfp->months[i], buf[count ^ 1]);
            iturhfp->months[i++] -= 1;
            count ^= 1;
          }
        }
      }
      if (std::strncmp("Path.hour", line, 9) == 0) {
        std::sscanf(line, "%*s %[^/\n]", instr);
        // If this contains no commas, then it is a single month.
        if (std::strchr(instr, ',') == nullptr) {
          std::sscanf(line, "%*s %d", &iturhfp->hrs[0]);
          iturhfp->hrs[0] -= 1;
        } else {
          char instr2[256];
          char* buf[2];
          int count = 0;
          buf[0] = instr;
          buf[1] = instr2;
          i = 0;
          retval = 2;
          while ((std::strlen(buf[count]) != 0) && (buf[count][0] != '/') &&
                 (retval == 2)) {
            retval = std::sscanf(buf[count], "%d, %[0-9 ,]", &iturhfp->hrs[i],
                                 buf[count ^ 1]);
            iturhfp->hrs[i++] -= 1;
            count ^= 1;  // swap use of the two buffers
          }
        }
      }
      if (std::strncmp("Path.SSN", line, 8) == 0) {
        std::sscanf(line, "%*s %d", &path->ssn);
      }
      if (std::strncmp("Path.frequency", line, 14) == 0) {
        std::sscanf(line, "%*s %[^/\n]", instr);
        // If this contains no commas, then it is a single month.
        if (std::strchr(instr, ',') == nullptr) {
          std::sscanf(line, "%*s %lf", &iturhfp->frqs[0]);
        } else {
          char instr2[256];
          char* buf[2];
          int count = 0;
          buf[0] = instr;
          buf[1] = instr2;
          i = 0;
          retval = 2;
          while ((std::strlen(buf[count]) != 0) && (buf[count][0] != '/') &&
                 (retval == 2)) {
            retval = std::sscanf(buf[count], "%lf, %[0-9 ,.]",
                                 &iturhfp->frqs[i++], buf[count ^ 1]);
            count ^= 1;
          }
        }
      }
      if (std::strncmp("Path.txpower", line, 12) == 0) {
        std::sscanf(line, "%*s %lf", &path->txpower);
      }
      if (std::strncmp("Path.BW", line, 7) == 0) {
        std::sscanf(line, "%*s %lf", &path->bw);
      }
      if (std::strncmp("Path.SNRr", line, 9) == 0) {
        std::sscanf(line, "%*s %lf", &path->snrr);
      }
      if (std::strncmp("Path.SNRXXp", line, 9) == 0) {
        std::sscanf(line, "%*s %d", &path->snrxxp);
      }
      if (std::strncmp("Path.ManMadeNoise", line, 17) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', instr);
        if (std::strcmp(instr, "RESIDENTIAL") == 0) {
          path->noise_p.man_made_noise = kResidential;
        } else if (std::strcmp(instr, "CITY") == 0) {
          path->noise_p.man_made_noise = kCity;
        } else if (std::strcmp(instr, "RURAL") == 0) {
          path->noise_p.man_made_noise = kRural;
        } else if (std::strcmp(instr, "QUIETRURAL") == 0) {
          path->noise_p.man_made_noise = kQuietRural;
        } else if (std::strcmp(instr, "NOISY") == 0) {
          path->noise_p.man_made_noise = kNoisy;
        } else if (std::strcmp(instr, "QUIET") == 0) {
          path->noise_p.man_made_noise = kQuiet;
        } else {  // This is a number
          std::sscanf(line, "%*s %lf", &path->noise_p.man_made_noise);
        }
      }
      if (std::strncmp("Path.Modulation", line, 15) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', instr);
        if (std::strcmp(instr, "DIGITAL") == 0) {
          path->modulation = kDigital;
        } else if (std::strcmp(instr, "ANALOG") == 0) {
          path->modulation = kAnalog;
        }
      }
      if (std::strncmp("Path.SIRr", line, 9) == 0) {
        std::sscanf(line, "%*s %lf", &path->sirr);
      }
      if (std::strncmp("Path.A", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &path->a);
      }
      if (std::strncmp("Path.TW", line, 7) == 0) {
        std::sscanf(line, "%*s %lf", &path->tw);
      }
      if (std::strncmp("Path.FW", line, 7) == 0) {
        std::sscanf(line, "%*s %lf", &path->fw);
      }
      if (std::strncmp("Path.T0", line, 7) == 0) {
        std::sscanf(line, "%*s %lf", &path->t0);
      }
      if (std::strncmp("Path.F0", line, 7) == 0) {
        std::sscanf(line, "%*s %lf", &path->f0);
      }
      if (std::strncmp("Path.SorL", line, 9) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', instr);
        if (std::strcmp(instr, "SHORTPATH") == 0) {
          path->sorl = kShortPath;
        } else if (std::strcmp(instr, "LONGPATH") == 0) {
          path->sorl = kLongPath;
        }
      }
      if (std::strncmp("RptFilePath", line, 11) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', iturhfp->rpt_file_path);
      }
      if (std::strncmp("RptFileFormat", line, 13) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', instr);

        // If this contains no bangs (|), then it is a single option.
        if (std::strchr(instr, '|') == nullptr) {
          iturhfp->rpt_file_format = OutputOption(instr);
        } else {
          char instr2[256];
          char* buf[2];
          int count = 0;
          buf[0] = instr;
          buf[1] = instr2;
          retval = 2;
          iturhfp->rpt_file_format = 0;
          while ((std::strlen(buf[count]) != 0) && (buf[count][0] != '/') &&
                 (retval == 2)) {
            retval = std::sscanf(buf[count], "%s | %[a-z,A-Z _|]", optstr,
                                 buf[count ^ 1]);
            iturhfp->rpt_file_format =
                iturhfp->rpt_file_format | OutputOption(optstr);
            count ^= 1;
          }
        }
      }
      if (std::strncmp("LL.lat", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ll.lat);
        iturhfp->l_ll.lat = iturhfp->l_ll.lat * kDegToRad;
      }
      if (std::strncmp("LL.lng", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ll.lng);
        iturhfp->l_ll.lng = iturhfp->l_ll.lng * kDegToRad;
      }
      if (std::strncmp("LR.lat", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_lr.lat);
        iturhfp->l_lr.lat = iturhfp->l_lr.lat * kDegToRad;
      }
      if (std::strncmp("LR.lng", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_lr.lng);
        iturhfp->l_lr.lng = iturhfp->l_lr.lng * kDegToRad;
      }
      if (std::strncmp("UL.lat", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ul.lat);
        iturhfp->l_ul.lat = iturhfp->l_ul.lat * kDegToRad;
      }
      if (std::strncmp("UL.lng", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ul.lng);
        iturhfp->l_ul.lng = iturhfp->l_ul.lng * kDegToRad;
      }
      if (std::strncmp("UR.lat", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ur.lat);
        iturhfp->l_ur.lat = iturhfp->l_ur.lat * kDegToRad;
      }
      if (std::strncmp("UR.lng", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ur.lng);
        iturhfp->l_ur.lng = iturhfp->l_ur.lng * kDegToRad;
      }
      // An alternative way to input data is by two points of the analysis
      // rectangle which is more efficient since 4 corner input is redundant The
      // south east corner of the analysis rectangle
      if (std::strncmp("SE.lat", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_lr.lat);
        iturhfp->l_lr.lat = iturhfp->l_lr.lat * kDegToRad;
      }
      if (std::strncmp("SE.lng", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_lr.lng);
        iturhfp->l_lr.lng = iturhfp->l_lr.lng * kDegToRad;
      }
      // The north west corner of the analysis rectangle
      if (std::strncmp("NW.lat", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ul.lat);
        iturhfp->l_ul.lat = iturhfp->l_ul.lat * kDegToRad;
      }
      if (std::strncmp("NW.lng", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->l_ul.lng);
        iturhfp->l_ul.lng = iturhfp->l_ul.lng * kDegToRad;
      }
      // Analysis window increments
      if (std::strncmp("latinc", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->latinc);
        iturhfp->latinc = iturhfp->latinc * kDegToRad;
      }
      if (std::strncmp("lnginc", line, 6) == 0) {
        std::sscanf(line, "%*s %lf", &iturhfp->lnginc);
        iturhfp->lnginc = iturhfp->lnginc * kDegToRad;
      }
      //
      if (std::strncmp("DataFilePath", line, 12) == 0) {
        // The name is between two quotes-find them.
        SubstringBetween(line, '\"', iturhfp->data_file_path);
      }
    }
    // Read the next line.
    std::fgets(line, 256, fp);
  }

  // There are optional ways to enter the analysis rectangle.
  // Determine if the user choose to inpout the analysis rectangle
  // defined by the north west and south east corner
  if ((iturhfp->l_lr.lat != kTooBig) && (iturhfp->l_lr.lng != kTooBig) &&
      (iturhfp->l_ll.lat == kTooBig) && (iturhfp->l_ll.lng == kTooBig) &&
      (iturhfp->l_ur.lat == kTooBig) && (iturhfp->l_ur.lng == kTooBig) &&
      (iturhfp->l_ul.lat != kTooBig) && (iturhfp->l_ul.lng != kTooBig)) {
    // Option 1: Is used so set the remaining corners
    iturhfp->l_ll.lat = iturhfp->l_lr.lat;  // South
    iturhfp->l_ll.lng = iturhfp->l_ul.lng;  // West
    iturhfp->l_ur.lat = iturhfp->l_ul.lat;  // North
    iturhfp->l_ur.lng = iturhfp->l_lr.lng;  // East
  }

  std::fclose(fp);

  return kRtnRicOk;
}

static void SubstringBetween(char instr[256], char searchchar, char* outstr) {
  char* frstchar;
  char* scndchar;

  int n;

  frstchar = std::strchr(instr, searchchar);
  scndchar = std::strrchr(instr, searchchar);
  if ((&frstchar[0] != nullptr) && (&scndchar[0] != nullptr)) {
    n = static_cast<int>(&scndchar[0] - &frstchar[0] - sizeof(char));
    std::strncpy(outstr, &frstchar[0] + sizeof(char), n);
    outstr[n] = '\0';
  } else {
    outstr[0] = '\0';
  }

  return;
}

// OutputOption() - This subroutine determines which variables the user
//  wants in a report file. Since some of the options are a subset of
//  others make sure that the select option is unique.
//
//  INPUTS
//    char optstr[256] This string is in the format:
//      RPT_OPTION1 | RPT_OPTION2 | RPT_OPTION# | ...
//      Where OPTION1, OPTION2 and OPTION3 are defined
//      in iturhfprop.h
//
//  OUTPUT
//    returns unsigned long where each bit field represents a
//      particular varable or set of variables as defined in
//      iturhfprop.h
// RPT_A*
static unsigned long OutputOption(char optstr[256]) {
  if (std::strncmp("RPT_ALL", optstr, 7) == 0) {
    return kRptAll;
  }
  // RPT_B*
  if (std::strncmp("RPT_BCR", optstr, 7) == 0) {
    return kRptBcr;
  }
  if ((std::strncmp("RPT_BMUF", optstr, 8) == 0) &&
      (std::strncmp("RPT_BMUFD", optstr, 9) != 0)) {
    return kRptBmuf;
  }
  if (std::strncmp("RPT_BMUFD", optstr, 9) == 0) {
    return kRptBmufd;
  }
  // RPT_D*
  if (std::strncmp("RPT_DUMPPATH", optstr, 12) == 0) {
    return kRptDumpPath;
  }
  if (std::strncmp("RPT_DOMMODE", optstr, 11) == 0) {
    return kRptDomMode;
  }
  if (std::strncmp("RPT_DMAX", optstr, 8) == 0) {
    return kRptDmax;
  }
  if ((std::strncmp("RPT_D", optstr, 5) == 0) &&
      (std::strncmp("RPT_DUMPPATH", optstr, 12) != 0) &&
      (std::strncmp("RPT_DMAX", optstr, 8) != 0) &&
      (std::strncmp("RPT_DOMMODE", optstr, 11) != 0)) {
    return kRptD;
  }
  // RPT_E*
  if (std::strncmp("RPT_ELE", optstr, 7) == 0) {
    return kRptEle;
  }
  if (std::strncmp("RPT_ESL", optstr, 7) == 0) {
    return kRptEsl;
  }
  if ((std::strncmp("RPT_E", optstr, 5) == 0) &&
      (std::strncmp("RPT_ELE", optstr, 7) != 0)) {
    return kRptE;
  }
  // RPT_G*
  if (std::strncmp("RPT_GRW", optstr, 7) == 0) {
    return kRptGrw;
  }
  // RPT_L*
  if (std::strncmp("RPT_LONG", optstr, 8) == 0) {
    return kRptLong;
  }
  // RPT_M*
  if (std::strncmp("RPT_MIR", optstr, 7) == 0) {
    return kRptMir;
  }
  // RPT_N*
  if (std::strncmp("RPT_N0_F2", optstr, 9) == 0) {
    return kRptN0F2;
  }
  if (std::strncmp("RPT_N0_E", optstr, 8) == 0) {
    return kRptN0E;
  }
  if (std::strncmp("RPT_NOISESOURCESD", optstr, 17) == 0) {
    return kRptNoiseSourcesd;
  }
  if ((std::strncmp("RPT_NOISESOURCES", optstr, 16) == 0) &&
      (std::strncmp("RPT_NOISESOURCESD", optstr, 17) != 0)) {
    return kRptNoiseSources;
  }
  if (std::strncmp("RPT_NOISETOTALD", optstr, 15) == 0) {
    return kRptNoiseTotald;
  }
  if ((std::strncmp("RPT_NOISETOTAL", optstr, 14) == 0) &&
      (std::strncmp("RPT_NOISETOTALD", optstr, 15) != 0)) {
    return kRptNoiseTotal;
  }
  // RPT_O*
  if (std::strncmp("RPT_OPMUFD", optstr, 10) == 0) {
    return kRptOpmufd;
  }
  if ((std::strncmp("RPT_OPMUF", optstr, 9) == 0) &&
      (std::strncmp("RPT_OPMUFD", optstr, 10) != 0)) {
    return kRptOpmuf;
  }
  if (std::strncmp("RPT_OCRS", optstr, 8) == 0) {
    return kRptOcrs;
  }
  if ((std::strncmp("RPT_OCR", optstr, 7) == 0) &&
      (std::strncmp("RPT_OCRS", optstr, 8) != 0)) {
    return kRptOcr;
  }
  // RPT_P*
  if (std::strncmp("RPT_PR", optstr, 6) == 0) {
    return kRptPr;
  }
  // RPT_R*
  if (std::strncmp("RPT_RSN", optstr, 7) == 0) {
    return kRptRsn;
  }
  if (std::strncmp("RPT_RXLOCATION", optstr, 14) == 0) {
    return kRptRxLocation;
  }
  // RPT_S*
  if (std::strncmp("RPT_SNRXX", optstr, 9) == 0) {
    return kRptSnrxx;
  }
  if (std::strncmp("RPT_SNRD", optstr, 8) == 0) {
    return kRptSnrd;
  }
  if ((std::strncmp("RPT_SNR", optstr, 7) == 0) &&
      (std::strncmp("RPT_SNRD", optstr, 8) != 0) &&
      (std::strncmp("RPT_SNRXX", optstr, 9) != 0)) {
    return kRptSnr;
  }
  if (std::strncmp("RPT_SIRD", optstr, 8) == 0) {
    return kRptSird;
  }
  if ((std::strncmp("RPT_SIR", optstr, 7) == 0) &&
      (std::strncmp("RPT_SIRD", optstr, 8) != 0)) {
    return kRptSir;
  }

  return 0;
}

// InitializeInput = Initializes all of the input parameters that are read
//   by
//   ReadInputConfiguration()
//
//   INPUT
//     ITURHFProp *iturhfp
//     PathData *path
//
//   OUTPUT
//     none
static void InitializeInput(ITURHFProp* iturhfp, PathData* path) {
  int i;

  std::sprintf(path->name, "Path Data");
  std::sprintf(path->txname, "Transmitter");
  path->l_tx.lat = 0.0;
  path->l_tx.lng = 0.0;
  std::sprintf(path->rxname, "Receiver");
  path->l_rx.lat = 0.0;
  path->l_rx.lng = 0.0;
  path->year = 2022;
  path->ssn = 99;
  path->txpower = 0.0;
  path->bw = 0.0;
  path->snrr = 0.0;
  path->snrxxp = 99;
  path->noise_p.man_made_noise = kNoisy;
  path->modulation = kAnalog;
  path->sirr = 0.0;
  path->a = 0.0;
  path->tw = 0.0;
  path->fw = 0.0;
  path->t0 = 0.0;
  path->f0 = 0.0;
  path->sorl = kShortPath;

  iturhfp->tx_gos = 0.0;
  iturhfp->rx_gos = 0.0;
  iturhfp->antenna_orientation = kPointAtEachOther;
  iturhfp->tx_bearing = 0.0;
  iturhfp->rx_bearing = 0.0;
  std::sprintf(iturhfp->tx_ant_file_path, ".");
  std::sprintf(iturhfp->rx_ant_file_path, ".");
  for (i = 0; i < kNumFreqs; i++) iturhfp->frqs[i] = 99.0;
  for (i = 0; i < kNumHours; i++) iturhfp->hrs[i] = 99;
  for (i = 0; i < kNumMonths; i++) iturhfp->months[i] = 99;
#ifdef _WIN32
  std::sprintf(iturhfp->rpt_file_path, ".");
#endif
  iturhfp->rpt_file_format = kRptAll;
  iturhfp->l_ll.lat = kTooBig;
  iturhfp->l_ll.lng = kTooBig;
  iturhfp->l_lr.lat = kTooBig;
  iturhfp->l_lr.lng = kTooBig;
  iturhfp->l_ul.lat = kTooBig;
  iturhfp->l_ul.lng = kTooBig;
  iturhfp->l_ur.lat = kTooBig;
  iturhfp->l_ur.lng = kTooBig;
  iturhfp->latinc = 1.0;
  iturhfp->lnginc = 1.0;
  std::sprintf(iturhfp->data_file_path, ".");

  return;
}

// ReadAntennaPattern() - Loads the pattern of one antenna, either isotropic
//   or from a VOACAP file.
//
//    INPUT
//      const char* file_path   Antenna file or "ISOTROPIC"
//      double bearing          Direction of the main beam (type 13 only)
//      double gos              Gain offset (isotropic only)
//      const char* end         "Rx" or "Tx", for messages
//      int open_error          Value to return if the file can't be used
//      bool silent
//
//    OUTPUT
//      Antenna* ant
static int ReadAntennaPattern(Antenna* ant, const char* file_path,
                              double bearing, double gos, const char* end,
                              int open_error, bool silent) {
  std::FILE* fp;
  char line[256] = "";
  int ant_type = 0;
  int retval;
  int i;

  if (std::strcmp(file_path, "ISOTROPIC") == 0) {
    IsotropicPattern(ant, gos, silent);
    std::strcpy(ant->name, "ISOTROPIC");
    return kRtnReadAntennaPatternsOk;
  }

  fp = std::fopen(file_path, "r");
  if (fp == nullptr) {
    if (!silent) {
      std::printf("Error opening %s. antenna file %.65s\n", end, file_path);
    }
    return open_error;
  }

  // VOACAP type antennas identify the antenna type on the fourth line; e.g.
  // 14    [ 2] Antenna Type..: 30 x (efficiency + 91 gain values) follow
  for (i = 0; i < 4; i++) {
    if (std::fgets(line, sizeof(line), fp) == nullptr) break;
  }
  std::sscanf(line, " %d", &ant_type);
  rewind(fp);

  switch (ant_type) {
    case 11:
      retval = ReadType11(ant, fp, silent);
      break;
    case 13:
      retval = ReadType13(ant, fp, bearing, silent);
      break;
    case 14:
      retval = ReadType14(ant, fp, silent);
      break;
    default:
      std::printf("Unsupported antenna type: %d\n", ant_type);
      retval = open_error;
  }

  std::fclose(fp);
  return retval;
}

int ReadAntennaPatterns(PathData* path, const ITURHFProp& iturhfp) {
  int retval;

  // User feedback
  if (!iturhfp.silent) {
    std::printf("ReadAntennaPatterns: Reading transmit and receive antenna\n");
  }

  // The antenna patterns are rotated to the correct azimuth here, before P533()
  // is run.
  retval = ReadAntennaPattern(&path->a_rx, iturhfp.rx_ant_file_path,
                              iturhfp.rx_bearing, iturhfp.rx_gos, "Rx",
                              kRtnErrCantOpenRxAntFile, iturhfp.silent);
  if (retval != kRtnReadAntennaPatternsOk) return retval;

  return ReadAntennaPattern(&path->a_tx, iturhfp.tx_ant_file_path,
                            iturhfp.tx_bearing, iturhfp.tx_gos, "Tx",
                            kRtnErrCantOpenTxAntFile, iturhfp.silent);
}
