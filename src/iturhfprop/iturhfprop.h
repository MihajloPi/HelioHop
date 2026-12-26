#ifndef ITURHFPROP_ITURHFPROP_ITURHFPROP_H_
#define ITURHFPROP_ITURHFPROP_ITURHFPROP_H_

#include <cstdio>
#include <ctime>

#include "p533.h"

// ITURHFProp

// constants

// The following constants are for the output field in structure ITURHFProp.

// Report output options
inline constexpr int kRptD = 2;       // 01 Path distance (km)
inline constexpr int kRptDmax = 4;    // 02 Path dmax (km) and Slant Range (km)
inline constexpr int kRptEle = 8;     // 03 Path elevation (Rad)
inline constexpr int kRptBmuf = 16;   // 04 Path basic MUF (MHz)
inline constexpr int kRptBmufd = 32;  // 05 BMUF deciles MUF50, MUF90 & MUF10
inline constexpr int kRptOpmuf = 64;  // 06 Operational MUF (MHz)
inline constexpr int kRptOpmufd = 128;  // 07 OPMUF deciles OPMUF90, OPMUF10
inline constexpr int kRptN0F2 = 256;    // 08 Lowest order F2 layer mode
inline constexpr int kRptN0E = 512;     // 09 Lowest order E layer mode
inline constexpr int kRptE =
    1024;  // 10 Field Strength (dB(1uV/m)) Es, El or Ei depending on distance
inline constexpr int kRptPr =
    2048;  // 11 Median received power, Pr, and the receive antenna gain, Grw
inline constexpr int kRptNoiseSources =
    4096;  // 12 Noise (Atmospheric) FaA, (Man-made) FaM & (Galactic) FaG (dB)
inline constexpr int kRptNoiseSourcesd =
    8192;  // 13 DuA, DlA, DuM, DlM, DuG, & DlG
inline constexpr int kRptNoiseTotald = 16384;  // 14 DuT & DlT
inline constexpr int kRptNoiseTotal = 32768;   // 15 Total Noise, FamT (dB)
inline constexpr int kRptSnr = 65536;          // 16 Signal-to-noise ratio (dB)
inline constexpr int kRptSnrd = 131072;        // 17 DuSN & DlSN
inline constexpr int kRptSnrxx =
    262144;  // 18 Signal-to-noise ratio (dB) at the desired reliability XX %
inline constexpr int kRptSir = 524288;  // 19 Signal-to-interference ratio (dB)
inline constexpr int kRptSird =
    1048576;  // 20 SIR decile variations DuSI & DlSI
inline constexpr int kRptRsn =
    2097152;  // 21 Digital modulation performance parameters RSN, RT & RF
inline constexpr int kRptBcr = 4194304;  // 22 Basic Circuit Relability (%)
inline constexpr int kRptOcr =
    8388608;  // 23 Overall Circuit Relability (%) without the consideration of
              // scattering
inline constexpr int kRptOcrs =
    16777216;  // 24 Overall Circuit Relability (%) considering of scattering
               // and Probocc (%)
inline constexpr int kRptMir = 33554432;  // 25 Multimode interference ratio (%)
inline constexpr int kRptRxLocation = 67108864;  // 26 Receiver location
inline constexpr int kRptDomMode = 134217728;    // 27 Dominant Mode
inline constexpr int kRptGrw = 268435456;        // 28
inline constexpr int kRptEsl =
    536870912;  // 29 Field Strength (dB(1uV/m)) Es and El
inline constexpr int kRptLong =
    1073741824;  // 30 Long path parameters Gap, E0, fM, fL, Ly and k[2]

// Choose all CSV output
inline constexpr unsigned long kRptAll = 4294967294UL;  // 2**(32) - 2

// RPT_DUMPPATHFILE - Dump the path structure everything else will be ignored
//      This option dumps all calculated path values which may
//      be helpful in debugging. The file created by the option is named
//      PDDddmmyy-hhnnss.txt - where the path data dump file is time stamped
//        dd = day
//        mm = month
//        yy = year
//        hh = hour
//        nn = minute
//        ss = seconds
inline constexpr unsigned long kRptDumpPath = 4294967295UL;
// End Report output options

// Return values

// Note: All return values from the driver program ITURHFProp >= 1000 and < 2000

// Return values for the following programs
//    RunITURHFProp()
//    ReadIonParameters()
//    ReadAntennaPatterns()
//    ValidateITURHFP()
//      main()

// Return ERROR >= 50 and < 80

inline constexpr int kRtnErrOpenOutputFile =
    50;  // ERROR: Can Not Open Output File
inline constexpr int kRtnErrP533Dll =
    51;  // ERROR: Can Not Find the P533 library
inline constexpr int kRtnErrCantOpenRxAntFile =
    52;  // ERROR: Can Not Open Recieve Antenna File
inline constexpr int kRtnErrCantOpenTxAntFile =
    53;  // ERROR: Can Not Open Transmit Antenna File
inline constexpr int kRtnErrAntennaOrn = 54;  // ERROR: Antenna Orientation
inline constexpr int kRtnErrTxBearing = 55;   // ERROR: Transmit Bearing
inline constexpr int kRtnErrRxBearing = 56;   // ERROR: Receive Bearing
inline constexpr int kRtnErrRxGos = 57;       // ERROR: Receive Gain Offset
inline constexpr int kRtnErrTxGos = 58;       // ERROR: Transmit Gain Offset
inline constexpr int kRtnErrLlLat = 59;  // ERROR: Invalid Lower Left Latitude
inline constexpr int kRtnErrLrLat = 60;  // ERROR: Invalid Lower Right Latitude
inline constexpr int kRtnErrUlLat = 61;  // ERROR: Invalid Upper Left Latitude
inline constexpr int kRtnErrUrLat = 62;  // ERROR: Invalid Upper Right Latitude
inline constexpr int kRtnErrLlLng = 63;  // ERROR: Invalid Lower Left Longitude
inline constexpr int kRtnErrLrLng = 64;  // ERROR: Invalid Lower Right Longitude
inline constexpr int kRtnErrUlLng = 65;  // ERROR: Invalid Upper Left Longitude
inline constexpr int kRtnErrUrLng = 66;  // ERROR: Invalid Upper Right Longitude
inline constexpr int kRtnErrLLat = 67;   // ERROR: Invalid Area Left Latitude
inline constexpr int kRtnErrULat = 68;   // ERROR: Invalid Area Right Latitude
inline constexpr int kRtnErrLLng = 69;   // ERROR: Invalid Area Left Longitude
inline constexpr int kRtnErrRLng = 70;   // ERROR: Invalid Area Right Longitude
inline constexpr int kRtnErrLl = 71;     // ERROR: Invalid Area Lower Latitude
inline constexpr int kRtnErrUl = 72;     // ERROR: Invalid Area Upper Latitude
inline constexpr int kRtnErrLr = 73;     // ERROR: Invalid Area Left Longitude
inline constexpr int kRtnErrUr = 74;     // ERROR: Invalid Area Right Longitude

// Returns ERROR for ITURHFProp - main()
inline constexpr int kRtnErrCommandLineArg = 75;  // ERROR: Invalid Command Line
inline constexpr int kRtnErrNoInputFile = 76;     // ERROR: Missing Input File

// Returns OKAY numbers Returns > 30 and <= 40
inline constexpr int kRtnIturhfpropOk = 32;       // RunITURHFProp()
inline constexpr int kRtnValidateIturhfpOk = 32;  // ValidateITURHFP()
inline constexpr int kRtnRicOk = 33;              // ReadInputConfiguration()

// Return from ITURHFProp
inline constexpr int kRtnMainOk = 0;  // Okay Calculation Completed

// End Return

inline constexpr int kNumHours = 24;
inline constexpr int kNumFreqs = 32;
inline constexpr int kNumMonths = 12;

// End returns for ITURHFProp Demonstration Program - main()

// End returns values

// Antenna orientation
// Transmit and receive antennas point main lobes at each other
// Typically used in point-to-point analyses
// This option expresses the desire of the user to have the antennas pointed at
// each other.
inline constexpr int kPointAtEachOther = 10;
// Transmit and receive antenna are at bearings chosen by the user.
inline constexpr int kManual = 11;
// End antenna orientation

// Casting to an (int) sometimes needs a little help to push it to the next int.
inline constexpr double kIntTweek = 1e-8;

// Empty string character
inline constexpr int kEmpty = '0';

// End constants

// Structures

// ITURHFProp structure are the input parameters to run p533().
struct ITURHFProp {
  // Output Report File
  std::FILE* rptfp;
  char rpt_file_path[256];
  long unsigned rpt_file_format;

  // Transmitter antenna input file
  std::FILE* txantfp;
  char tx_ant_file_path[256];
  double
      tx_bearing;  // This is where the main beam of the tx antenna is pointing.
  double tx_gos;   // The pattern gain offset

  // Receiver antenna input file
  std::FILE* rxantfp;
  char rx_ant_file_path[256];
  double
      rx_bearing;  // This is where the main beam of the rx antenna is pointing.
  double rx_gos;   // The pattern gain offset

  // Hours
  int hrs[kNumHours];  // Hours array
  int ihr;             // Hours index
  int ihrend;          // Total number of hours to process

  // Frequency
  double frqs[kNumFreqs];
  int ifrq;
  int ifrqend;

  // Month
  int months[kNumMonths];
  int imnth;
  int imnthend;

  // Area of interest is defined by four corners.
  // It is assumed that the corners are typically:
  //    L_UL would be the north west corner of the area of interest
  //    L_UR would be the north east corner of the area of interest
  //    L_LL would be the south west corner of the area of interest
  //    L_LR would be the south east corner of the area of interest
  Location l_ul;
  Location l_ur;
  Location l_lr;
  Location l_ll;

  int ilatend;
  int ilngend;

  int ilat;
  int ilng;

  double latinc;
  double lnginc;

  int antenna_orientation;

  std::tm* time;

  char data_file_path[256];

  const char* p533_ver;    // P533() Version number
  const char* p533_compt;  // P533() Compile time

  bool silent;       // Silent flag
  bool header;       // Print header flag
  bool csv_rfc4180;  // Create an RFC4180 formatted output csv file.
};

// End structures

// Prototypes

// Note: The arguments passed are by reference (pointer) if the subroutine
// changes the argument within it.
//       Otherwise arguments are passed by value. There are a few cases that the
//       only reason that the arguments
//     are passed by reference was because the next level program required it.
// Any subroutines prototyped here are used external to the file that contains
// them. There may be local subroutines in each program file; consult them for
// more details. These subroutines were developed as the code was being written
// in the order necessary. If the order is maintained, the correspondence will
// be preserved between the code and the recommendation ITU-R P.533-12. In this
// regard, the order of execution of the subroutines is important because
// calculations in P.533-12 build on one another.

// iturhfprop.cpp Prototype
int RunITURHFProp(PathData* path, ITURHFProp* iturhfp);

// dump_path_data.cpp Prototype
void DumpPathData(const PathData& path, const ITURHFProp& iturhfp);
int Degrees(double coord);
int Minutes(double coord);
int Seconds(double coord);
int Hours(double time);
int TimeMinutes(double time);
void PrintITUHeader(std::FILE* fp, char* time, const char* p533_ver,
                    const char* p372_ver);

// report.cpp Prototype
void Report(const PathData& path, const ITURHFProp& iturhfp);

// read_input_configuration.cpp Prototype
int ReadAntennaPatterns(PathData* path, const ITURHFProp& iturhfp);

// validate_iturhfp.cpp Prototype
int ValidateITURHFP(const ITURHFProp& iturhfp);

// read_input_configuration.cpp PRototype
int ReadInputConfiguration(char in_file_path[256], ITURHFProp* iturhfp,
                           PathData* path);

// End prototypes

// End ITURHFProp
#endif  // ITURHFPROP_ITURHFPROP_ITURHFPROP_H_
