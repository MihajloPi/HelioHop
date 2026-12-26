#include <cstdio>
#include <cstdlib>

#include "common.h"
#include "noise.h"

int main() {
  NoiseParams noise_p;
  double man_made_noise = kResidential;
  double longitude = 10.0 * kDegToRad;
  double latitude = 40.0 * kDegToRad;
  double frequency_mhz = 10.0;
  int hour = 7;
  int month = 1;
  const char* data_file_path = ".\\";

  AllocateNoiseMemory(&noise_p);
  std::printf("AllocateNoiseMemory() Run Successful\n");

  ReadFamDud(&noise_p, data_file_path, month);
  std::printf("ReadFamDud() Run Successful\n\n");

  std::printf("ManMadeNoise: %f\n", man_made_noise);
  std::printf("longitude: %f\n", longitude);
  std::printf("latitude: %f\n", latitude);
  std::printf("frequency: %f\n", frequency_mhz);
  std::printf("hour: %d\n", hour);
  std::printf("month: %d\n\n", month);

  Noise(&noise_p, hour, longitude, latitude, frequency_mhz);
  std::printf("Noise Run Successful\n\n");

  std::printf("FaA: %f\n", noise_p.fa_a);
  std::printf("DuA: %f\n", noise_p.du_a);
  std::printf("DlA: %f\n", noise_p.dl_a);
  std::printf("FaM: %f\n", noise_p.fa_m);
  std::printf("DuM: %f\n", noise_p.du_m);
  std::printf("DlM: %f\n", noise_p.dl_m);
  std::printf("FaG: %f\n", noise_p.fa_g);
  std::printf("DuG: %f\n", noise_p.du_g);
  std::printf("DlG: %f\n", noise_p.dl_g);
  std::printf("DuT: %f\n", noise_p.du_t);
  std::printf("DlT: %f\n", noise_p.dl_t);
  std::printf("FamT: %f\n", noise_p.fam_t);

  std::printf("ManMadeNoise: %f\n", noise_p.man_made_noise);

  // for(i=0; i<6; i++) {
  //   for(j=0; j<16; j++) {
  //     for(k=0; k<29; k++) {
  //       printf("fakp[%d][%d][%d]: %f\n", i, j, k, noise_p.fakp[i][j][k]); }
  //   }
  // }
  //
  // for(j=0; j<6; j++) {
  //   for(k=0; k<2; k++) {
  //     printf("fakabp[%d][%d]: %f\n", j, k, noise_p.fakabp[j][k]);
  //   };
  // };
  //
  // for(i=0; i<5; i++) {
  //   for(j=0; j<12; j++) {
  //     for(k=0; k<5; k++) {
  //       printf("dud[%d][%d][%d]: %f\n", i, j, k, noise_p.dud[i][j][k]);
  //     };
  //   };
  // };
  //
  // for(j=0; j<12; j++) {
  //   for(k=0; k<14; k++) {
  //     printf("fam[%d][%d]: %f\n", j, k, noise_p.fam[j][k]);
  //   };
  // };

  std::printf("path->dud addr             %p\n",
              static_cast<void*>(&noise_p.dud));
  std::printf("\tpath->dud[0][0][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.dud[0][0][0]), noise_p.dud[0][0][0]);
  std::printf("\tpath->dud[4][0][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.dud[4][0][0]), noise_p.dud[4][0][0]);
  std::printf("\tpath->dud[0][11][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.dud[0][11][0]),
              noise_p.dud[0][11][0]);
  std::printf("\tpath->dud[0][0][4] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.dud[0][0][4]), noise_p.dud[0][0][4]);
  std::printf("path->fam addr           %p\n",
              static_cast<void*>(&noise_p.fam));
  std::printf("\tpath->fam[0][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fam[0][0]), noise_p.fam[0][0]);
  std::printf("\tpath->fam[11][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fam[11][0]), noise_p.fam[11][0]);
  std::printf("\tpath->fam[0][13] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fam[0][13]), noise_p.fam[0][13]);
  std::printf("path->fakp addr           %p\n",
              static_cast<void*>(&noise_p.fakp));
  std::printf("\tpath->fakp[0][0][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakp[0][0][0]),
              noise_p.fakp[0][0][0]);
  std::printf("\tpath->fakp[5][0][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakp[5][0][0]),
              noise_p.fakp[5][0][0]);
  std::printf("\tpath->fakp[0][15][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakp[0][15][0]),
              noise_p.fakp[0][15][0]);
  std::printf("\tpath->fakp[0][0][28] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakp[0][0][28]),
              noise_p.fakp[0][0][28]);
  std::printf("path->fakabp addr           %p\n",
              static_cast<void*>(&noise_p.fakabp));
  std::printf("\tpath->fakabp[0][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakabp[0][0]), noise_p.fakabp[0][0]);
  std::printf("\tpath->fakabp[5][0] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakabp[5][0]), noise_p.fakabp[5][0]);
  std::printf("\tpath->fakabp[0][1] addr             %p contents %lf\n",
              static_cast<void*>(&noise_p.fakabp[0][1]), noise_p.fakabp[0][1]);

  return 0;
}
