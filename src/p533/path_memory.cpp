#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "array_memory.h"
#include "common.h"
#include "p533.h"

// Dimensions of the ionospheric maps foF2 and M(3000)F2
constexpr int kMapHrs = 24;   // Hours
constexpr int kMapLng = 241;  // Longitudes at 1.5 degree increments
constexpr int kMapLat = 121;  // Latitudes at 1.5 degree increments
constexpr int kMapSsn =
    2;  // SSN (12-month smoothed sun spot numbers) high and low

// Dimensions of the foF2 variability array
constexpr int kVarSeason = 3;  // 1) WINTER 2) EQUINOX 3) SUMMER
constexpr int kVarHrs = 24;    // Hours
constexpr int kVarLat = 19;    // Latitudes 0 to 90 by 5 degrees
constexpr int kVarSsn = 3;     // 1) R12 < 50 2) 50 <= R12 <= 100 3) R12 > 100
constexpr int kVarDecile = 2;  // 1) lower 2) upper

constexpr int kAntAzimuths = 360;  // Azimuths in every antenna pattern

constexpr int kMapDim[4] = {kMapHrs, kMapLng, kMapLat, kMapSsn};
constexpr int kVarDim[5] = {kVarSeason, kVarHrs, kVarLat, kVarSsn, kVarDecile};

// Allocates the Antenna structure (Part of the PathData struct).  This
// function is called when the antenna types have been defined which in
// turn define the dimensions of the required data structure.
int AllocateAntennaMemory(Antenna* ant, int freqn, int azin, int elen) {
  const int dim[3] = {freqn, azin, elen};

  ant->freqn = freqn;
  ant->freqs = static_cast<double*>(std::malloc(freqn * sizeof(double)));
  ant->pattern = AllocateArray<double**>(dim);
  if ((ant->freqs == nullptr) || (ant->pattern == nullptr))
    return kRtnErrAllocateAnt;

  return kRtnAllocateP533Ok;
}

static void FreeAntennaMemory(Antenna* ant) {
  const int dim[3] = {ant->freqn, kAntAzimuths,
                      1};  // The last level needs no size to be freed

  FreeArray(ant->pattern, dim);
  std::free(ant->freqs);
}

// AllocatePathMemory() - Allocates the memory necessary for the path
//   structure. The data must be read into these structures elsewhere.
//
//    INPUT
//      PathData *path
//
//    OUTPUT
//      path->fof2
//      path->m3kf2
//      path->fof2var
//      path->noise_p
//
//    SUBROUTINES
//      AllocateNoiseMemory() (P372)
int AllocatePathMemory(PathData* path) {
  // The TX and RX antenna arrays are allocated when parsing the input files
  // (e.g. ReadType13) as the array size varies with the antenna type and the
  // number of frequencies for which pattern data is available. The arrays are
  // free'd in FreePathMemory.
  path->a_tx.pattern = nullptr;
  path->a_tx.freqs = nullptr;
  path->a_tx.freqn = 0;
  path->a_rx.pattern = nullptr;
  path->a_rx.freqs = nullptr;
  path->a_rx.freqn = 0;

  path->fof2 = AllocateArray<float***>(kMapDim);
  if (path->fof2 == nullptr) return kRtnErrAllocateFof2;

  path->m3kf2 = AllocateArray<float***>(kMapDim);
  if (path->m3kf2 == nullptr) return kRtnErrAllocateM3kf2;

  path->fof2var = AllocateArray<double****>(kVarDim);
  if (path->fof2var == nullptr) return kRtnErrAllocateFof2Var;

  if (AllocateNoiseMemory(&path->noise_p) != kRtnAllocateP372Ok)
    return kRtnErrAllocateNoise;

  return kRtnAllocateP533Ok;
}

// FreePathMemory() - Frees the memory that was dynamically allocated for
//   the structure PathData path
//
//   INPUT
//     PathData *path
//
//   OUTPUT
//     None
//
//   SUBROUTINES
//     FreeNoiseMemory() (P372)
int FreePathMemory(PathData* path) {
  int retval;

  FreeArray(path->fof2, kMapDim);
  FreeArray(path->m3kf2, kMapDim);
  FreeArray(path->fof2var, kVarDim);

  FreeAntennaMemory(&path->a_tx);
  FreeAntennaMemory(&path->a_rx);

  retval = FreeNoiseMemory(&path->noise_p);
  if (retval != kRtnNoiseFreed) return retval;

  return kRtnPathFreed;
}
