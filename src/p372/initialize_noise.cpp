#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "noise.h"

void InitializeNoise(NoiseParams* noise_p) {
  noise_p->fa_a = kTinyDb;
  noise_p->fa_g = kTinyDb;
  noise_p->fa_m = kTinyDb;
  noise_p->fam_t = kTinyDb;

  noise_p->dl_a = kTinyDb;
  noise_p->dl_g = kTinyDb;
  noise_p->dl_m = kTinyDb;
  noise_p->du_g = kTinyDb;
  noise_p->du_m = kTinyDb;
  noise_p->dl_t = kTinyDb;
  noise_p->du_a = kTinyDb;
  noise_p->du_t = kTinyDb;
}
