#ifndef ITURHFPROP_NOISE_H_
#define ITURHFPROP_NOISE_H_

// Noise calculation (See ITU-R P.372).
inline constexpr double kCity = 0.0;
inline constexpr double kResidential = 1.0;
inline constexpr double kRural = 2.0;
inline constexpr double kQuietRural = 3.0;
inline constexpr double kNoisy = 4.0;
inline constexpr double kQuiet = 5.0;

// MakeNoise().
inline constexpr int kMnNoPrint = 0;
inline constexpr int kMnPrintToStdOut = 1;
inline constexpr int kMnPrintToFile = 2;

// Return ERROR >= 200 and < 220.
// Return ERROR from ReadFamDud().
// ERROR: Can Not Open Coefficient File.
inline constexpr int kRtnErrOpenCoeffFile = 201;

// Return ERROR from AllocatePathMemory(), FreePathMemory() and InputDump().
// ERROR: Allocating Memory for DuD.
inline constexpr int kRtnErrAllocateDud = 202;
// ERROR: Allocating Memory for Fam.
inline constexpr int kRtnErrAllocateFam = 203;
// ERROR: Allocating Memory for FakP.
inline constexpr int kRtnErrAllocateFakp = 204;
// ERROR: Allocating Memory for FakABP// Return ERROR from P533().
inline constexpr int kRtnErrAllocateFakabp = 205;
// ERROR: Can Not Open the P372 library.
inline constexpr int kRtnErrP372Dll = 206;
// ERROR: Allocating Memory for Noise Structure.
inline constexpr int kRtnErrAllocateNoise = 207;
// ERROR: Can't open output file in MakeNoise().
inline constexpr int kRtnErrMnCantOpenFile = 208;

// Return OKAY > 20 and <= 30.
// AllocatePathMemory().
inline constexpr int kRtnAllocateP372Ok = 21;
// ReadFamDud(),
inline constexpr int kRtnReadFamdudOk = 22;
// noise_memory.cpp FreeNoiseMemory().
inline constexpr int kRtnNoiseFreed = 23;
// Noise().
inline constexpr int kRtnNoiseOk = 24;
// Noise() Man-made noise override.
inline constexpr int kRtnNoiseManmadeOk = 25;
// MakeNoise() Stand alone P372 caller.
inline constexpr int kRtnMakeNoiseOk = 26;

struct FamStats {
  int tmblk;         // Timeblock
  double fa;         // Atmospheric noise in dB above kT0b at 1 MHz
  double sigma_fam;  // Standard deviation of values, Fam
  double du;         // Ratio of upper decile to median value, Fam
  double sigma_du;   // Standard deviations of values of Du
  double dl;         // Ratio of median value, Fam, to lower decile
  double sigma_dl;   // Standard deviation of values of Dl
};

struct NoiseParams {
  // Output Parameters
  double fa_a;   // Atmospheric noise
  double du_a;   // Atmospheric noise upper decile
  double dl_a;   // Atmospheric noise lower decile
  double fa_m;   // Man-made noise
  double du_m;   // Man-made noise upper decile
  double dl_m;   // Man-made noise lower decile
  double fa_g;   // Galactic noise
  double du_g;   // Galactic noise upper decile
  double dl_g;   // Galactic noise lower decile
  double du_t;   // Total noise upper decile
  double dl_t;   // Total noise lower decile
  double fam_t;  // Total noise

  // Non-Output Parameters
  double man_made_noise;
  double*** fakp;
  double** fakabp;
  double** fam;
  double*** dud;
};

int AllocateNoiseMemory(NoiseParams* noise_p);
int FreeNoiseMemory(NoiseParams* noise_p);
int Noise(NoiseParams* noise_p, int hour, double rlng, double rlat,
          double frequency);
int ReadFamDud(NoiseParams* noise_p, const char* data_file_path, int month);
void InitializeNoise(NoiseParams* noise_p);
const char* P372CompileTime();
const char* P372Version();
void AtmosphericNoise(NoiseParams* noise_p, int iutc, double rlng, double rlat,
                      double frequency);
void AtmosphericNoiseLT(NoiseParams* noise_p, FamStats* fam_s, int lrxmt,
                        double rlng, double rlat, double frequency);
// Note: MakeNoise() requires decimal degrees lat and lng.
int MakeNoise(int month, int hour, double lat, double lng, double freq,
              double mmnoise, char* datafilepath, double* out, int pntflag);

#endif  // ITURHFPROP_NOISE_H_
