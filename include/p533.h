#ifndef ITURHFPROP_P533_H_
#define ITURHFPROP_P533_H_

// Operating system preprocessor directives
#include <cstdio>

#include "noise.h"
// End External Preprocessor Dependancies

// P533

// Conventions
// Latitude and Longitude used by P533 are to be in radians under the
// following convention:
//     latitude (-90.0 - +90.0)
//           S=-     N=+
//     longitude (-180.0 - +180.0)
//            W=-      E=+

// Indicies for Magfit() The gyrofrequency and magnetic dip are calculated at a
// height
//    of either 100 or 300 km. For absorption calculation 100 km is typically
//    used while 300 km is used for other calculations.
inline constexpr int kHr100Km = 0;  // height = 100 (km)
inline constexpr int kHr300Km = 1;  // height = 300 (km)

// Returns

// Note: All error numbers in the calculation engine P533() are < 1000

// Return ERROR >= 100 and < 150

// Returns from ValidData()
inline constexpr int kRtnErrYear = 100;   // ERROR: Invalid Input Year
inline constexpr int kRtnErrMonth = 101;  // ERROR: Invalid Input Month
inline constexpr int kRtnErrHour = 102;   // ERROR: Invalid Input Hour
inline constexpr int kRtnErrManmadeNoise =
    103;  // ERROR: Invalid Input Man-Made Noise
inline constexpr int kRtnErrNoFof2Data =
    104;  // ERROR: Invalid Input Missing foF2 array data
inline constexpr int kRtnErrNoM3kf2Data =
    105;  // ERROR: Invalid Input Missing M(3000)F2 array data
inline constexpr int kRtnErrNoDudData =
    106;  // ERROR: Invalid Input Missing DuD array data
inline constexpr int kRtnErrNoFamData =
    107;  // ERROR: Invalid Input Missing Fam array data
inline constexpr int kRtnErrNoFof2VarData =
    108;  // ERROR: Invalid Input Missing foF2 Variability array data
inline constexpr int kRtnErrSsn = 109;  // ERROR: Invalid Input Sun Spot Number
inline constexpr int kRtnErrModulation =
    110;                                      // ERROR: Invalid Input Modulation
inline constexpr int kRtnErrFrequency = 111;  // ERROR: Invalid Input Frequency
inline constexpr int kRtnErrBw = 112;         // ERROR: Invalid Input Bandwidth
inline constexpr int kRtnErrTxPower =
    113;  // ERROR: Invalid Input Transmit Power
inline constexpr int kRtnErrSnrr =
    114;  // ERROR: Invalid Input Required Signal-to-Noise ratio
inline constexpr int kRtnErrSirr =
    115;  // ERROR: Invalid Input Required Signal-to-Interference ratio
inline constexpr int kRtnErrF0 = 116;  // ERROR: Invalid Input F0
inline constexpr int kRtnErrT0 = 117;  // ERROR: Invalid Input T0
inline constexpr int kRtnErrA =
    118;  // ERROR: Invalid Input Digital Modulation Amplitude ratio
inline constexpr int kRtnErrTw =
    119;  // ERROR: Invalid Input Digital Modulation Time Window
inline constexpr int kRtnErrFw =
    120;  // ERROR: Invalid Input Digital Modulation Frequency Window
inline constexpr int kRtnErrLTx =
    121;  // ERROR: Invalid Input Transmit Location
inline constexpr int kRtnErrLRx = 122;  // ERROR: Invalid Input Receive Location
inline constexpr int kRtnErrRxAntennaPattern =
    123;  // ERROR: Invalid Input Receive Antenna Pattern
inline constexpr int kRtnErrTxAntennaPattern =
    124;  // ERROR: Invalid Input Transmit Antenna Pattern
inline constexpr int kRtnErrSnrxxp =
    125;  // ERROR: Invalid Input SNRXX Percentage
// END returns from ValidData()

// Return ERROR from AllocatePathMemory(), FreePathMemory() and InputDump()
inline constexpr int kRtnErrAllocateFof2 =
    131;  // ERROR: Allocating Memory for foF2
inline constexpr int kRtnErrAllocateM3kf2 =
    132;  // ERROR: Allocating Memory for M(3000)F2
inline constexpr int kRtnErrAllocateFof2Var =
    133;  // ERROR: Allocating Memory for foF2 Variability
inline constexpr int kRtnErrAllocateTx =
    134;  // ERROR: Allocating Memory for Tx Antenna Pattern
inline constexpr int kRtnErrAllocateRx =
    135;  // ERROR: Allocating Memory for Rx Antenna Pattern
inline constexpr int kRtnErrAllocateAnt =
    137;  // ERROR: Allocating Memory for Antenna Pattern

// Return ERROR from ReadAntennaPatterns() ReadType13()
inline constexpr int kRtnErrCantOpenAntFile =
    138;  // ERROR: Can Not Open Recieve Antenna File

// Return ERROR from ReadP1239()
inline constexpr int kRtnErrCantOpenP1239File =
    139;  // ERROR: Can Not Open foF2 Variability file "P1239-2 Decile
          // Factors.txt"
inline constexpr int kRtnErrNotP12393 = 140;  // ERROR: Invalid P.1239-3 File

// Return ERROR from ReadIonParametersTxt()
inline constexpr int kRtnErrReadIonParameters =
    141;  // ERROR: Can Not Open Ionospheric Parameters File

// Return OKAY > 10 and <= 20
inline constexpr int kRtnAllocateP533Ok = 11;         // AllocatePathMemory()
inline constexpr int kRtnPathFreed = 12;              // FreePathMemory()
inline constexpr int kRtnInputDumpOk = 13;            // InputDump()
inline constexpr int kRtnReadIonParaOk = 14;          // ReadIonParameters()
inline constexpr int kRtnReadP1239Ok = 15;            // ReadP1239()
inline constexpr int kRtnReadAntennaPatternsOk = 16;  // ReadAntennaPatterns()
inline constexpr int kRtnValidDataOk = 17;            // ValidatePath()

inline constexpr int kRtnP533Ok = 10;  // P533()

// End Returns
// ******************************************************************** End
// Returns

// Control point index names for readability
// These are defined from the sense of the short model
// Please note these change meaning when the long model is exclusively used
// i.e when the path->distance is > 9000 km. This is done for diagnostic
// purposes.
inline constexpr int kT1k = 0;  // T + 1000 (km)
// Note: Alternative use in long model penetration point closest to the
// trasmitter at the current hour
inline constexpr int kTd02 = 1;  // T + d0/2 (km)
// Note: Alternative use in long model as T + dM/2
inline constexpr int kMp = 2;    // path mid-path (km)
inline constexpr int kRd02 = 3;  // R - d0/2 (km)
// Note: Alternative use in lone model as R - dM/2
inline constexpr int kR1k = 4;  // R - 1000 (km)
// Note: Alternative use in long model at last penetration point, 2*nL, at
// current hour

// foF2 variability index names for readability
inline constexpr int kWinter = 0;
inline constexpr int kEquinox = 1;
inline constexpr int kSummer = 2;

// Decile flags
inline constexpr int kDl = 0;  // Lower decile
inline constexpr int kDu = 1;  // Upper decile

inline constexpr int kDay =
    0;  // DAY index for the rop array in MUFOperational()
inline constexpr int kNight =
    1;  // NIGHT index for the rop array in MUFOperational()

inline constexpr int kJan = 0;
inline constexpr int kFeb = 1;
inline constexpr int kMar = 2;
inline constexpr int kApr = 3;
inline constexpr int kMay = 4;
inline constexpr int kJun = 5;
inline constexpr int kJul = 6;
inline constexpr int kAug = 7;
inline constexpr int kSep = 8;
inline constexpr int kOct = 9;
inline constexpr int kNov = 10;
inline constexpr int kDec = 11;

// For the determination of the lowest order E and F2 mode
inline constexpr int kNoLowestMode = 99;

// For the determination of the dominant mode
inline constexpr int kNoDominantMode = 99;

// Modulation flags
inline constexpr int kAnalog = 0;
inline constexpr int kDigital = 1;

// Short or long path flags
inline constexpr int kShortPath = 0;
inline constexpr int kLongPath = 1;

// Minimum Elevation Angle (degrees) for the Short model
inline constexpr double kMinEleAngleShort = 3.0;
// Minimum Elevation Angle (degree) for the Long model
inline constexpr double kMinEleAngleLong = 3.0;

// Maximum Sun Spot Number
inline constexpr int kMaxSsn = 160;

// Maximum number of F2 modes
inline constexpr int kMaxF2Mds = 6;

// Maximum number of E modes
inline constexpr int kMaxEmds = 3;

// Maximum number of modes
inline constexpr int kMaxMds = kMaxEmds + kMaxF2Mds;

// Direction of the AntennaGain()
inline constexpr int kTxToRx = 1;
inline constexpr int kRxToTx = 2;

// Testing
// E Layer Screening switch
inline constexpr bool kNoELayerScreening = true;
// Testing

// End constants

// Structures

// The naming convention of structures is that the first letter is
// capitalized and instances of that structure in other structures use
// all-cap abbreviations. Thus, a ControlPt structure in a mode structure is
// a cp and a location structure is a L or L_. This note may help as one
// delves into the code.
//
// The cp[kMp] structure in the path is a special midpoint control point.
//
// The lowest index of the md_f2 and md_e structure arrays are to be the
// lowest order mode where the lowest order mode is the lowest index + 1

struct Location {
  double lat, lng;
};

struct SolarParameters {
  double ha;    // hour angle (radians)
  double sha;   // Sunrise/sunset hour angle (radians)
  double sza;   // Solar zenith angle (radians)
  double decl;  // Solar declination (radians)
  double eot;   // Equation of time (minutes)
  double lsr;   // local sunrise (hours)
  double lsn;   // local solar noon (hours)
  double lss;   // local sunset (hours)
};

struct ControlPt {
  Location l;
  double distance;  // This is the distance (km) from the transmitter to the CP
                    // and not the hop range
  double foe;       // E layer critical frequency (MHz)
  double fof2;      // F2 layer critical frequency (MHz)
  double m3kf2;     // F2 layer critical frequency @ 3000 km (MHz)
  double dip[2];    // Magnetic dip (radians)
  double fh[2];     // Gyrofrequency (MHz)
  double ltime;     // Time (hours UTC). LocalTime() gives the local time
  double hr;        // Mirror reflection point (km)
  double x;         // foE/foF2 ratio used in the calculation of the F2MUF
  // Solar parameters
  SolarParameters sun;
};

struct Mode {
  // Define the myriad of MUFs
  double bmuf;  // Basic MUF (MHz). Typically there is no difference between the
                // basic and the 50% MUF The BMUF is checked to see if it is !=
                // 0.0 to determine if the mode exists
  double muf90;    // MUF exceeded for 90% of the days of the month (MHz)
  double muf50;    // MUF exceeded for 50% of the days of the month(MHz)
  double muf10;    // MUF exceeded for 10% of the days of the month(MHz)
  double opmuf;    // Operation MUF(MHz)
  double opmuf10;  // Operation MUF exceeded 10% of the days of the month(MHz)
  double opmuf90;  // Operation MUF exceeded 90% of the days of the month(MHz)
  double fprob;    // Probability that the mode is supported at the frequency of
                   // interest
  double deltal;   // Lower decile for the MUF calculations
  double deltau;   // Upper decile for the MUF calculations
  // Other parameters associated with the mode
  double hr;   // Reflection height for the mode
  double fs;   // E-Layer screening frequency for F2 modes only(MHz)
  double lb;   // < 9000 km path basic loss
  double ew;   // < 9000 km field strength(dB(1 uV/m))
  double ele;  // Elevation angle
  double prw;  // Receiver power (dBW)
  double grw;  // Receive antenna gain (dBi)
  double tau;  // Time delay
  int mc;
};

struct Beam {
  double azm;  // Azimuth
  double ele;  // Elevation angle
  double g;    // Gain for the azimuth and elevation
};

struct Antenna {
  char name[256];

  // Int used to track the number of frequencies for which we have pattern
  // data
  // (e.g. the size of the freqs array).
  int freqn;

  // An array to store the frequencies we have pattern data for.
  double* freqs;

  // 3D double pointer to the antenna pattern data
  // [freq_index][azimuth][elevation]
  // The following is assumed about the antenna pattern when the program is run:
  //    i) The orientation is correct. The antenna pattern is in the orientation
  //    as it would be on the Earth. ii) The data is valid. It is the
  //    responsibility of the calling program to ensure this.
  double*** pattern;
};

// Any "adjustment" to the contents of the structure PathData to make indices
// out of some of the variables, such as month and hour are done in
// InitializePath()

struct PathData {
  // User-provided Input

  char name[256];    // The path name
  char txname[256];  // The transmitter name
  char rxname[256];  // The receiver name

  int year;
  int month;  // Note: This is 0 - 11
  int hour;   // Note: This is an hour index 0 - 23
              //       Where 1 - 24 UTC is required add one and rollover
  int ssn;    // 12-month smoothed sun sport number a.k.a. R12

  int modulation;  // Modulation flag

  int sorl;  //  Short or long path switch

  double frequency;  // Frequency (MHz)
  double bw;         // Bandwidth (Hz)

  double txpower;  // Transmitter power (dB(1 kW))

  int snrxxp;   // Required signal-to-noise ration (%) of the time (1 to 99)
  double snrr;  // Required signal-to-noise ratio (dB)
  double sirr;  // Required signal-to-interference ratio (dB)

  // Parameters for approximate basic circuit reliability for digital modulation
  double f0;  // Frequency dispersion at a level -10 dB relative to the peak
              // signal amplitude
  double t0;  // Time spread at a level -10 dB relative to the peak signal
              // amplitude

  // Parameters for digitial modulation performance
  double a;   // Required A ratio (dB)
  double tw;  // Time window (msec)
  double fw;  // Frequency window (Hz)

  Location l_tx, l_rx;
  Antenna a_tx, a_rx;

  // End User Provided Input

  // Array pointers
  // The advantage of having these pointers in the PathData structure is that
  // p533() can be re-entered with the data allocations intact since they are
  // determined and loaded externally to p533(). This is done to make area
  // coverage calculations, multiple hours and/or any calculations that require
  // the path be examined for another location or time within the current month.
  // If the month changes foF2 and M3kF2 will have to be reloaded, while the
  // pointer fof2var does not since it is for the entire year Pointers to array
  // extracted from the coefficients in ~/IonMap directory
  float**** fof2;   // foF2
  float**** m3kf2;  // M(3000)F2
  // Pointer to array extracted from the file "P1239-2 Decile Factors.txt"
  double*****
      fof2var;  // foF2 Variablity from ITU-R P.1239-2 TABLE 2 and TABLE 3

  // End Array Pointers

  // Calculated Parameters
  int season;  // This is used for MUF calculations
  double
      distance;  // This is the great circle distance (km) between the rx and tx
  double ptick;  // Slant range
  double dmax;   // d sub max (km) determined as a function of the midpoint of
                 // the path and other parameter
  double b;      // Intermediate value when calculating dmax also determined at
                 // midpoint of the path
  double ele;    // For paths that are longer than 9000 km this is the composite
                 // elevation angle

  // MUFs
  double bmuf;     // Basic MUF (MHz)
  double muf50;    // MUF exceeded for 50% of the days of the month (MHz)
  double muf90;    // MUF exceeded for 90% of the days of the month (MHz)
  double muf10;    // MUF exceeded for 10% of the days of the month (MHz)
  double opmuf;    // Operation MUF (MHz)
  double opmuf90;  // OPMUF exceeded for 90% of the days of the month (MHz)
  double opmuf10;  // OPMUF exceeded for 10% of the days of the month (MHz)
  // Highest probable frequency, HPF, is 10% MUF (MHz)
  // Optimum working frequency, FOT, is 90% MUF (MHz)

  int n0_f2;  // Lowest order F2 mode ( 0 to MAXF2MODES )
  int n0_e;   // Lowest order E mode ( 0 to 2 )

  // Signal powers
  double es;  // The overall resultant equivalent median sky-wave field strength
              // for path->distance < 7000 km
  double el;  // The overall resultant median field strength for paths->distance
              // > 9000 km
  double ei;  // For paths->distance between 7000 and 9000 km the interpolated
              // resultant median field strength
  double ep;  // The Path Field Strength (dBu) Depending on the path distance
              // this is either Es, El or Ei.
  double pr;  // Median available receiver power

  // Short path (< 7000 km) parameters
  double lz;  //  "Not otherwise included" loss

  // Long path (> 9000 km) parameters
  double e0;    // The free-space field strength for 3 MW EIRP
  double gap;   // Focusing on long distance gain (dB)
  double ly;    // "Not otherwise included" loss
  double fm;    // Upper reference frequency
  double fl;    // Lower reference frequency
  double f;     // f(f, fH, fL, fM) in eqn 28 P.533-12
  double fh;    // Mean gyrofrequency
  double gtl;   // Largest antenna gain in the range 0 to 8 degrees
  double k[2];  // Correction factor

  // Signal-to-noise ratio
  double
      snr;  // Median resultant signal-to-noise ratio (dB) for bandwidth b (Hz)
  double du_sn;  // Upper decile deviation of the signal-to-noise ratio (dB)
  double dl_sn;  // Lower decile deviation of the signal-to-noise ratio (dB)

  // Signal-to-noise at the required reliability
  double snrxx;  //

  // Digitially modulated system stats
  double sir;  // Signal-to-interference ratio (db)
  double
      du_si;  // Upper decile deviation of the signal-to-interference ratio (db)
  double
      dl_si;  // Lower decile deviation of the signal-to-interference ratio (db)
  double rsn;  // Probability that the required SNR is achieved
  double rt;   // Probability that the required time spread T0 is not exceeded
  double
      rf;  // Probability that the required frequency spread f0 is not exceeded

  // Reliability
  double bcr;      // Basic circuit reliability
  double ocr;      // Overall circuit reliability without scattering
  double ocrs;     // Overall circuit reliability with scattering
  double mir;      // Multimode interference
  double probocc;  // Probability of scattering occuring

  // Antenna related parameters

  // Grw
  //  path->distance <= 7000 km
  //    Grw is the "lossless receiving antenna of gain Grw
  //    (dB relative to an isotropic radiator) in the direction of signal
  //    incidence" Grw will be the dominant mode gain
  //  path->distance >= 9000 km
  //    Grw is the "largest value of receiving antenna gain at the required
  //    azimuth in the elevation range 0 to 8 degrees."
  double grw;

  // Transmitter EIRP
  double eirp;

  // There are a maximum of 5 CP from P.533-12 Table 1d)
  // See the constants above for "Control point index names for readability"
  ControlPt cp[5];

  // ITU-R P.533-12 5.2.1 modes considered "Up to three E modes (for paths up to
  // 4000 km) and up to six F2 modes are selected" In part three of P.533-12 it
  // would have been easier to make all nine modes in one array for digitally
  // modulated systems. To increase the readability and because the method often
  // treats layers differently the modes are separated by layer.
  Mode md_f2[kMaxF2Mds];
  Mode md_e[kMaxEmds];

  // The following are conveniences for examining data
  // The variables *dm_ptr and dm_idx are set in MedianAvailableReceiverPower()
  Mode* dm_ptr;  // Pointer to the dominant mode
  int dm_idx;    // Index to the dominant mode (0-2) E layer (3-8) F2 layer

  // Noise Structure
  NoiseParams noise_p;

  // the P372 library Information
  const char* p372_ver;    // P372() Version number
  const char* p372_compt;  // P372() Compile time

  // End Calculated Parameters
};

// End Structures

// Prototypes

// Note: The arguments passed are by reference (pointer) if the subroutine
// changes the argument within it.
//       Otherwise arguments are passed by value. There are a few cases that the
//       only reason that the arguments
//     are passed by reference was because the next level program required it.
// Any subroutines prototyped here are used external to the file that contains
// them. There may be local subroutines in each program file, consult them for
// more details. These subroutines were developed as the code was being written
// in the order necessary. If the order is maintained then the correspondence
// will be be preserved between the code and the recommendation ITU-R P.533-12.
// In that regard the order of execution of the subroutines is important since
// calculations in P.533-12 build on one another.

// calculate_cp_parameters.cpp Prototype
void CalculateCPParameters(PathData* path, ControlPt* here);
void CalculateSolarParameters(ControlPt* here, int month, double hour);
// Calculates only the zenith angle of the Sun (rad), here->sun.sza, for each
// hour index: 0 is 01 UTC. The points must have the same location.
void CalculateZenithAngles(ControlPt here[24], int month);
double BilinearInterpolation(double ll, double lr, double ul, double ur,
                             double r, double c);
void IonosphericParameters(ControlPt* here, float**** fof2, float**** m3kf2,
                           int hour, int ssn);
// The same for `count` hours from `hour`, with one point for each. All points
// must have the location of the first.
void IonosphericParametersOfHours(ControlPt* here, float**** fof2,
                                  float**** m3kf2, int hour, int count,
                                  int ssn);
void FindfoE(ControlPt* here, int month, int hour, int ssn);

// initialize_path.cpp Prototype
//  Only three of the five control points are determined in InitializePath() T +
//  1000, M and R - 1000. The control points T + d0/2 and R - d0/2  are
//  determined in MUFBasic()
void InitializePath(PathData* path);

// p533.cpp Prototype for the P533 propagation model engine
int P533(PathData* path);
const char* P533Version();
const char* P533CompileTime();

// geometry.cpp Prototypes
void GreatCirclePoint(Location here, Location there, ControlPt* midpnt,
                      double distance, double fraction);
double GreatCircleDistance(Location here, Location there);
void GeomagneticCoords(Location here, Location* there);
double Bearing(Location here, Location there, int direction);

// validate_path.cpp Prototype
int ValidatePath(PathData* path);

// magfit.cpp Prototype
void Magfit(ControlPt* here, double height);
// The same as Magfit() at 100 km and at 300 km, but faster
void MagfitBothHeights(ControlPt* here);

// MUFBasic Prototype
//  Note MUFBasic() determines the control points T + d0/2 and R - d0/2
void MUFBasic(PathData* path);
double CalcCd(double d, double dmax);
double CalcF2DMUF(ControlPt* cp, double distance, double dmax, double b);
double CalcDmax(ControlPt* cp);
double CalcB(ControlPt* cp);

// muf_variability.cpp Prototype
void MUFVariability(PathData* path);
double FindfoF2var(const PathData& path, double hour, double lat, int decile);
double LocalTime(const ControlPt& cp);

// muf_operational.cpp Prototype
void MUFOperational(PathData* path);

// e_layer_screening_frequency.cpp Prototype
void ELayerScreeningFrequency(PathData* path);
double ElevationAngle(double dh, double hr);
double IncidenceAngle(double deltaf, double hr);

// median_skywave_field_strength_short.cpp Prototype
void MedianSkywaveFieldStrengthShort(PathData* path);
double AntennaGain(const PathData& path, const Antenna& ant, double delta,
                   int direction);
void ZeroCP(ControlPt* cp);

// median_skywave_field_strength_long.cpp Prototype
void MedianSkywaveFieldStrengthLong(PathData* path);
double AntennaGain08(const PathData& path, const Antenna& ant, int direction,
                     double* elevation);

// between_7000km_and_9000km.cpp Prototypes
void Between7000kmand9000km(PathData* path);

// median_available_receiver_power.cpp Prototypes
void MedianAvailableReceiverPower(PathData* path);

// circuit_reliability.cpp Prototype
void CircuitReliability(PathData* path);

// path_memory.cpp prototype
int AllocatePathMemory(PathData* path);
int FreePathMemory(PathData* path);
int AllocateAntennaMemory(Antenna* ant, int freqn, int azin, int elen);

// input_dump.cpp Prototype
int InputDump(PathData* path);

// Antenna file AND COEFFICIENT routines
int ReadType11(Antenna* ant, std::FILE* fp, bool silent);
int ReadType13(Antenna* ant, std::FILE* fp, double bearing, bool silent);
int ReadType14(Antenna* ant, std::FILE* fp, bool silent);
void IsotropicPattern(Antenna* ant, double g, bool silent);
int ReadIonParametersBin(int month, float**** fof2, float**** m3kf2,
                         char data_file_path[256], bool silent);
int ReadIonParametersTxt(PathData* path, char data_file_path[256], bool silent);
int ReadP1239(PathData* path, const char* data_file_path);
void SetAntennaPatternVal(PathData* path, int tx_or_rx, int azimuth,
                          int elevation, double value);

// Testing Routines
int SizeofPathData();

// End Prototypes

// End P533
#endif  // ITURHFPROP_P533_H_
