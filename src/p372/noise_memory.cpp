#include "array_memory.h"
#include "noise.h"

namespace {

// Dimensions of the noise coefficient tables
constexpr int kFakpDim[3] = {6, 16, 29};
constexpr int kFakabpDim[2] = {6, 2};
constexpr int kDudDim[3] = {5, 12, 5};
constexpr int kFamDim[2] = {12, 14};

}  // namespace

// Allocates the tables fakp, fakabp, fam and dud of noise_p. The data must be
// read into them elsewhere, see ReadFamDud().
int AllocateNoiseMemory(NoiseParams* noise_p) {
  noise_p->dud = AllocateArray<double**>(kDudDim);
  if (noise_p->dud == nullptr) return kRtnErrAllocateDud;

  noise_p->fam = AllocateArray<double*>(kFamDim);
  if (noise_p->fam == nullptr) return kRtnErrAllocateFam;

  noise_p->fakp = AllocateArray<double**>(kFakpDim);
  if (noise_p->fakp == nullptr) return kRtnErrAllocateFakp;

  noise_p->fakabp = AllocateArray<double*>(kFakabpDim);
  if (noise_p->fakabp == nullptr) return kRtnErrAllocateFakabp;

  return kRtnAllocateP372Ok;
}

// Frees the tables that AllocateNoiseMemory() allocated.
int FreeNoiseMemory(NoiseParams* noise_p) {
  FreeArray(noise_p->dud, kDudDim);
  FreeArray(noise_p->fam, kFamDim);
  FreeArray(noise_p->fakp, kFakpDim);
  FreeArray(noise_p->fakabp, kFakabpDim);
  return kRtnNoiseFreed;
}
