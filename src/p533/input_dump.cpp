#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "p533.h"

// InputDump() - Dumps the path passed in so that it can be examined for
//   proper passing.
//
//    INPUT
//      PathData *path
//
//    OUTPUT
//      prints the path data for trouble shooting the use of the library
//
//    SUBROUTINES
//      None
int InputDump(PathData* path) {
  std::printf("Dumping input to P533 DLL\n");
  std::printf("Path structure address (path) 0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(path));
  std::printf("\n");
  std::printf("path->name addr          0x%" PRIxPTR " contents %s\n",
              reinterpret_cast<std::uintptr_t>(&path->name), path->name);
  std::printf("path->txname addr        0x%" PRIxPTR " contents %s\n",
              reinterpret_cast<std::uintptr_t>(&path->txname), path->txname);
  std::printf("path->rxname addr        0x%" PRIxPTR " contents %s\n",
              reinterpret_cast<std::uintptr_t>(&path->rxname), path->rxname);
  std::printf("path->year addr          0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->year), path->year);
  std::printf("path->month addr         0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->month), path->month);
  std::printf("path->hour addr          0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->hour), path->hour);
  std::printf("path->SSN addr           0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->ssn), path->ssn);
  std::printf("path->Modulation addr    0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->modulation),
              path->modulation);
  std::printf("path->SorL addr          0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->sorl), path->sorl);
  std::printf("\n");
  std::printf("path->frequency addr     0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->frequency),
              path->frequency);
  std::printf("path->BW addr            0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->bw), path->bw);
  std::printf("path->txpower addr       0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->txpower), path->txpower);
  std::printf("\n");
  std::printf("path->SNRXXp addr        0x%" PRIxPTR " contents %d\n",
              reinterpret_cast<std::uintptr_t>(&path->snrxxp), path->snrxxp);
  std::printf("path->SNRr addr          0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->snrr), path->snrr);
  std::printf("path->SIRr addr          0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->sirr), path->sirr);
  std::printf("\n");
  std::printf("path->F0 addr            0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->f0), path->f0);
  std::printf("path->T0 addr            0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->t0), path->t0);
  std::printf("path->A addr             0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->a), path->a);
  std::printf("path->TW addr            0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->tw), path->tw);
  std::printf("path->FW addr            0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fw), path->fw);
  std::printf("\n");
  std::printf("path->L_tx addr          0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->l_tx));
  std::printf("path->L_tx.lat addr      0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->l_tx.lat),
              path->l_tx.lat);
  std::printf("path->L_tx.lng addr      0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->l_tx.lng),
              path->l_tx.lng);
  std::printf("\n");
  std::printf("path->A_tx addr          0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->a_tx));
  std::printf("path->A_tx.name addr     0x%" PRIxPTR " contents %s\n",
              reinterpret_cast<std::uintptr_t>(&path->a_tx.name),
              path->a_tx.name);
  std::printf("path->A_tx.pattern addr  0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->a_tx.pattern));
  std::printf("\tpath->A_tx.pattern[0][0][0] addr     0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&(path->a_tx.pattern[0][0][0])),
              path->a_tx.pattern[0][0][0]);
  std::printf("\tpath->A_tx.pattern[0][0][90] addr    0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&(path->a_tx.pattern[0][0][90])),
              path->a_tx.pattern[0][0][90]);
  std::printf(
      "\tpath->A_tx.pattern[0][359][0] addr   0x%" PRIxPTR " contents %lf\n",
      reinterpret_cast<std::uintptr_t>(&(path->a_tx.pattern[0][359][0])),
      path->a_tx.pattern[0][359][0]);
  std::printf(
      "\tpath->A_tx.pattern[0][359][90] addr  0x%" PRIxPTR " contents %lf\n",
      reinterpret_cast<std::uintptr_t>(&(path->a_tx.pattern[0][359][90])),
      path->a_tx.pattern[0][359][90]);
  std::printf("\n");
  std::printf("path->L_rx addr          0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->l_rx));
  std::printf("path->L_rx.lat addr      0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->l_rx.lat),
              path->l_rx.lat);
  std::printf("path->L_rx.lng addr      0x%" PRIxPTR " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->l_rx.lng),
              path->l_rx.lng);
  std::printf("\n");
  std::printf("path->A_rx addr          0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx));
  std::printf("path->A_rx.name addr     0x%" PRIxPTR " contents %s\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx.name),
              path->a_rx.name);
  std::printf("path->A_rx.pattern addr  0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx.pattern));
  std::printf("\tpath->A_rx.pattern[0][0][0] addr     0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx.pattern[0][0][0]),
              path->a_rx.pattern[0][0][0]);
  std::printf("\tpath->A_rx.pattern[0][0][90] addr    0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx.pattern[0][0][90]),
              path->a_rx.pattern[0][0][90]);
  std::printf("\tpath->A_rx.pattern[0][359][0] addr   0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx.pattern[0][359][0]),
              path->a_rx.pattern[0][359][0]);
  std::printf("\tpath->A_rx.pattern[0][359][90] addr  0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->a_rx.pattern[0][359][90]),
              path->a_rx.pattern[0][359][90]);
  std::printf("\n");
  std::printf("path->foF2 addr          0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2));
  std::printf("\tpath->foF2[0][0][0][0] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2[0][0][0][0]),
              path->fof2[0][0][0][0]);
  std::printf("\tpath->foF2[23][0][0][0] addr      0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2[23][0][0][0]),
              path->fof2[23][0][0][0]);
  std::printf("\tpath->foF2[0][240][0][0] addr     0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2[0][240][0][0]),
              path->fof2[0][240][0][0]);
  std::printf("\tpath->foF2[0][0][120][0] addr     0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2[0][0][120][0]),
              path->fof2[0][0][120][0]);
  std::printf("\tpath->foF2[0][0][0][1] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2[0][0][0][1]),
              path->fof2[0][0][0][1]);
  std::printf("path->M3kF2 addr         0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->m3kf2));
  std::printf("\tpath->M3kF2[0][0][0][0] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->m3kf2[0][0][0][0]),
              path->m3kf2[0][0][0][0]);
  std::printf("\tpath->M3kF2[23][0][0][0] addr      0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->m3kf2[23][0][0][0]),
              path->m3kf2[23][0][0][0]);
  std::printf("\tpath->M3kF2[0][240][0][0] addr     0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->m3kf2[0][240][0][0]),
              path->m3kf2[0][240][0][0]);
  std::printf("\tpath->M3kF2[0][0][120][0] addr     0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->m3kf2[0][0][120][0]),
              path->m3kf2[0][0][120][0]);
  std::printf("\tpath->M3kF2[0][0][0][1] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->m3kf2[0][0][0][1]),
              path->m3kf2[0][0][0][1]);
  std::printf("path->foF2var addr       0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var));
  std::printf("\tpath->foF2var[0][0][0][0][0] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var[0][0][0][0][0]),
              path->fof2var[0][0][0][0][0]);
  std::printf("\tpath->foF2var[2][0][0][0][0] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var[2][0][0][0][0]),
              path->fof2var[2][0][0][0][0]);
  std::printf("\tpath->foF2var[0][23][0][0][0] addr      0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var[0][23][0][0][0]),
              path->fof2var[0][23][0][0][0]);
  std::printf("\tpath->foF2var[0][0][18][0][0] addr      0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var[0][0][18][0][0]),
              path->fof2var[0][0][18][0][0]);
  std::printf("\tpath->foF2var[0][0][0][2][0] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var[0][0][0][2][0]),
              path->fof2var[0][0][0][2][0]);
  std::printf("\tpath->foF2var[0][0][0][0][1] addr       0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->fof2var[0][0][0][0][1]),
              path->fof2var[0][0][0][0][1]);
  std::printf("path->noiseP.dud addr\t\t\t 0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.dud));
  std::printf("\tpath->noiseP.dud[0][0][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.dud[0][0][0]),
              path->noise_p.dud[0][0][0]);
  std::printf("\tpath->noiseP.dud[4][0][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.dud[4][0][0]),
              path->noise_p.dud[4][0][0]);
  std::printf("\tpath->noiseP.dud[0][11][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.dud[0][11][0]),
              path->noise_p.dud[0][11][0]);
  std::printf("\tpath->noiseP.dud[0][0][4] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.dud[0][0][4]),
              path->noise_p.dud[0][0][4]);
  std::printf("path->noiseP.fam addr           0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fam));
  std::printf("\tpath->noiseP.fam[0][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fam[0][0]),
              path->noise_p.fam[0][0]);
  std::printf("\tpath->noiseP.fam[11][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fam[11][0]),
              path->noise_p.fam[11][0]);
  std::printf("\tpath->noiseP.fam[0][13] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fam[0][13]),
              path->noise_p.fam[0][13]);
  std::printf("path->noiseP.fakp addr           0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakp));
  std::printf("\tpath->noiseP.fakp[0][0][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakp[0][0][0]),
              path->noise_p.fakp[0][0][0]);
  std::printf("\tpath->noiseP.fakp[5][0][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakp[5][0][0]),
              path->noise_p.fakp[5][0][0]);
  std::printf("\tpath->noiseP.fakp[0][15][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakp[0][15][0]),
              path->noise_p.fakp[0][15][0]);
  std::printf("\tpath->noiseP.fakp[0][0][28] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakp[0][0][28]),
              path->noise_p.fakp[0][0][28]);
  std::printf("path->noiseP.fakabp addr           0x%" PRIxPTR "\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakabp));
  std::printf("\tpath->noiseP.fakabp[0][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakabp[0][0]),
              path->noise_p.fakabp[0][0]);
  std::printf("\tpath->noiseP.fakabp[5][0] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakabp[5][0]),
              path->noise_p.fakabp[5][0]);
  std::printf("\tpath->noiseP.fakabp[0][1] addr\t\t\t 0x%" PRIxPTR
              " contents %lf\n",
              reinterpret_cast<std::uintptr_t>(&path->noise_p.fakabp[0][1]),
              path->noise_p.fakabp[0][1]);
  std::printf("\n");

  std::printf("\n\n");
  std::printf("**************** Atmospheric Coefficients ****************\n");
  std::printf("\tFor coefficient map see: NTIA Report 85-173 \n");
  std::printf(
      "\tAtmospheric Radio Noise: Worldwide Levels and Other "
      "Characteristics\n");
  std::printf("\tSpaulding and Washburn]\n");
  std::printf("\tTable 6 page 56\n");
  std::printf("**********************************************************\n");
  for (int k = 0; k < 6; k++) {
    std::printf("******************* TIME BLOCK %02d **********************\n",
                k);
    std::printf("\t\tAlpha(%02d,%02d)\t\t\tBeta(%02d,%02d)\n", 0, k, 1, k);
    std::printf("\t\t%f\t\t\t\t%f\n", path->noise_p.fakabp[0][k],
                path->noise_p.fakabp[1][k]);
    std::printf("\tCHI\t\tMIXED LATITUDE AND LONGITUDE COEFFICIENTS\n");
    for (int i = 0; i < 29; i++) {
      std::printf("%f\t", path->noise_p.fakp[k][15][i]);
      for (int j = 0; j <= 4; j++) {
        std::printf("%f\t", path->noise_p.fakp[k][j][i]);
      }
      std::printf("\n\t\t\t");
      for (int j = 5; j <= 9; j++) {
        std::printf("%f\t", path->noise_p.fakp[k][j][i]);
      }
      std::printf("\n\t\t\t");
      for (int j = 10; j <= 14; j++) {
        std::printf("%f\t", path->noise_p.fakp[k][j][i]);
      }
      std::printf("\n");
    }
  }

  return kRtnInputDumpOk;
}
