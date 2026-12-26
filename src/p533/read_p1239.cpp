#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "common.h"
#include "p533.h"

// ReadP1239() - Read the file "P1239-2 Decile Factors.txt", which is Table
//   2 and 3 in ITU-R P1239-2 (10/09). The data in this file are the decile
//   factors for within-the-month variations of foF2.
//
//     INPUT
//       PathData *path
//
//     OUTPUT
//       data is written into the array path.fof2var
int ReadP1239(PathData* path, const char* data_file_path) {
  int i, k, m, n;
  int /*hrs,*/ season, lat, ssn, decile;
  char line[256];  // There are 80 characters in the line.
  char substr[45];
  char in_file_path[256];

  std::FILE* fp;

  std::strcpy(in_file_path, data_file_path);
  std::strcat(in_file_path, "P1239-3 Decile Factors.txt");

  fp = std::fopen(in_file_path, "r");  // Open the file. Home
  if (fp == nullptr) {
    std::printf(
        "ReadP1239: ERROR Can't find input file 'P1239-3 Decile "
        "Factors.txt'\n");
    std::printf("\t\t<%s>\n", in_file_path);
    return kRtnErrCantOpenP1239File;
  }

  season = 3;  // 3 seasons
               //    1) WINTER 2) EQUINOX 3) SUMMER
  // hrs = 24; // 24 hours
  lat = 19;    // 19 latitude by 5
               //      0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70,
               //      75, 80, 85, 90
  ssn = 3;     // 3 SSN ranges
               //    1) R12 < 50 2) 50 <= R12 <= 100 3) R12 > 100
  decile = 2;  // 2 deciles
               //  1) lower 2) upper

  std::fgets(line, 256, fp);
  std::fgets(line, 256, fp);

  // Now read numbers for the lower decile.
  for (n = 0; n < decile; n++) {    // 2 deciles lower and upper
    for (i = 0; i < season; i++) {  // Three seasons
      for (m = 0; m < ssn; m++) {   // Three sunspot ranges
        // Read the next four lines of text.
        std::fgets(line, 256, fp);
        std::fgets(line, 256, fp);
        std::fgets(line, 256, fp);
        std::fgets(line, 256, fp);
        for (k = lat - 1; k >= 0;
             k--) {  // 19 latitudes counting backward to make the indices
                     // correspond to increasing latitude
          // Read the next latitude line of text
          std::fgets(line, 256, fp);
          // Scan 1 string latitude and 24 numbers corresponding to hours
          std::sscanf(
              line,
              "%s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf "
              "%lf %lf %lf %lf %lf %lf %lf %lf %lf/n",
              substr, &path->fof2var[i][0][k][m][n],
              &path->fof2var[i][1][k][m][n], &path->fof2var[i][2][k][m][n],
              &path->fof2var[i][3][k][m][n], &path->fof2var[i][4][k][m][n],
              &path->fof2var[i][5][k][m][n], &path->fof2var[i][6][k][m][n],
              &path->fof2var[i][7][k][m][n], &path->fof2var[i][8][k][m][n],
              &path->fof2var[i][9][k][m][n], &path->fof2var[i][10][k][m][n],
              &path->fof2var[i][11][k][m][n], &path->fof2var[i][12][k][m][n],
              &path->fof2var[i][13][k][m][n], &path->fof2var[i][14][k][m][n],
              &path->fof2var[i][15][k][m][n], &path->fof2var[i][16][k][m][n],
              &path->fof2var[i][17][k][m][n], &path->fof2var[i][18][k][m][n],
              &path->fof2var[i][19][k][m][n], &path->fof2var[i][20][k][m][n],
              &path->fof2var[i][21][k][m][n], &path->fof2var[i][22][k][m][n],
              &path->fof2var[i][23][k][m][n]);
        }
      }
    }
  }

  std::fclose(fp);  // Close the file.

  return kRtnReadP1239Ok;
}
