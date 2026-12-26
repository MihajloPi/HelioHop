#include "read_coeff.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// ReadCoeff() Reads the harmonized coefficient files from Peter Suessman.
// The files have been renamed from Suessman's implementation to COEFFXX.TXT
// from itucofXX.txt, where XX is a two-digit number that represents the
// month. The names were changed so the binary names and the text file names
// correspond. The binary and text coefficients will be included in this
// project. For this implementation of ITU-R P.533-10 the only values that
// are used from these coefficient files are the arrays dud[][][] and
// fam[][] for the calculation of the atmospheric noise. There are many
// other parameters in this set of coefficient files which can be retrieved
// in a simmilar manner to the extraction of dud[][][] and fam[][].
//
//   Although this routine was designed to be used with p533(), it can be
//   used with read_coeff.h for other programs.
//
//   INPUT
//     struct IonoCoeff *Coeff
//     int month - Month index
//     long what_to_read - Flag to determine what is to be extracted from the
//       Coeff file
//
//   OUTPUT
//     struct IonoCoeff *Coeff - The Coeff structure will contain pointers
//       to the the desired data from the coefficient file
void ReadCoeff(struct IonoCoeff* coeff, int month, long what_to_read) {
  int i, j, k;
  int n, m;

  // A is the array that is read into from the file and aids in reshaping the
  // target arrays in the Coeff structure
  double* a;

  char line[256];

  char coeff_file[14];
  char in_file_path[270];

  std::FILE* fp;

  std::strcpy(in_file_path, "..\\..\\..\\data\\coeffs\\txt\\");
  std::sprintf(coeff_file, "COEFF%02dW.txt", month);
  std::strcat(in_file_path, coeff_file);

  fp = std::fopen(in_file_path, "r");
  if (fp == nullptr) {
    std::printf("ReadCoeff: ERROR Can't find input file - %s\n", in_file_path);
    std::printf("Press Enter...");
    std::getchar();
    return;
  };

  // Clear the Coeff structure
  NullCoeffArrays(coeff);

  // Read the first header line
  std::fgets(line, 256, fp);

  // Store the header name
  std::strcpy(coeff->name, line);

  // if2(10) & xf2(13,76,2)

  if ((what_to_read & kGetXf2) == kGetXf2) {
    // Create the if2 array
    coeff->if2 = (int*)std::malloc(10 * sizeof(int));
    // Create the xf2 array
    coeff->xf2 = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xf2[n] = (double**)std::malloc(76 * sizeof(double*));
      for (m = 0; m < 76; m++) {
        coeff->xf2[n][m] = (double*)std::malloc(13 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(13 * 76 * 2 * sizeof(double));

    // Read the line "if2(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the if2 array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->if2 + 0, coeff->if2 + 1,
                coeff->if2 + 2, coeff->if2 + 3, coeff->if2 + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->if2 + 5, coeff->if2 + 6,
                coeff->if2 + 7, coeff->if2 + 8, coeff->if2 + 9);
    // Read the line "xf2(13,76,2)"
    std::fgets(line, 256, fp);

    // Read 395 lines into the array
    for (n = 0; n < 395; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 76; j++) {
        for (k = 0; k < 13; k++) {
          coeff->xf2[i][j][k] = *(a + 76 * 13 * i + 13 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 400; n++) {
      std::fgets(line, 256, fp);
    }
  };

  // ifm3(10) & xfm3(9,49,2)

  if ((what_to_read & kGetXfm3) == kGetXfm3) {
    // Create the ifm3 array
    coeff->ifm3 = (int*)std::malloc(10 * sizeof(int));
    // Create the xfm3 array
    coeff->xfm3 = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xfm3[n] = (double**)std::malloc(49 * sizeof(double*));
      for (m = 0; m < 49; m++) {
        coeff->xfm3[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 49 * 2 * sizeof(double));

    // Read the line "ifm3(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the ifm3 array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ifm3, coeff->ifm3 + 1,
                coeff->ifm3 + 2, coeff->ifm3 + 3, coeff->ifm3 + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ifm3 + 5, coeff->ifm3 + 6,
                coeff->ifm3 + 7, coeff->ifm3 + 8, coeff->ifm3 + 9);
    // Read the line "xfm3(19,49,2)"
    std::fgets(line, 256, fp);

    // Read 176 lines into the array A
    for (n = 0; n < 176; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf\n", a + 5 * n, a + 5 * n + 1);

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 49; j++) {
        for (k = 0; k < 9; k++) {
          coeff->xfm3[i][j][k] = *(a + 49 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 181; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // ie(10) & xe(9,22,2)
  if ((what_to_read & kGetXe) == kGetXe) {
    // Create the ie array
    coeff->ie = (int*)std::malloc(10 * sizeof(int));
    // Create the xe array
    coeff->xe = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xe[n] = (double**)std::malloc(22 * sizeof(double*));
      for (m = 0; m < 22; m++) {
        coeff->xe[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 22 * 2 * sizeof(double));

    // Read the line "ie(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the ie array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ie, coeff->ie + 1,
                coeff->ie + 2, coeff->ie + 3, coeff->ie + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ie + 5, &coeff->ie + 6,
                coeff->ie + 7, coeff->ie + 8, &coeff->ie + 9);
    // Read the line "xe(13,76,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 79; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 22; j++) {
        for (k = 0; k < 9; k++) {
          coeff->xe[i][j][k] = *(a + 22 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 84; n++) {
      std::fgets(line, 256, fp);
    }
  };

  // iesu(10) & xesu(5,55,2)
  if ((what_to_read & kGetXesu) == kGetXesu) {
    // Create the iesu array
    coeff->iesu = (int*)std::malloc(10 * sizeof(int));
    // Create the xesu array
    coeff->xesu = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xesu[n] = (double**)std::malloc(55 * sizeof(double*));
      for (m = 0; m < 55; m++) {
        coeff->xesu[n][m] = (double*)std::malloc(5 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(5 * 55 * 2 * sizeof(double));

    // Read the line "iesu(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the iesu array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->iesu, coeff->iesu + 1,
                coeff->iesu + 2, coeff->iesu + 3, coeff->iesu + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->iesu + 5, &coeff->iesu + 6,
                coeff->iesu + 7, coeff->iesu + 8, &coeff->iesu + 9);
    // Read the line "xesu(13,76,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 110; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    };

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 55; j++) {
        for (k = 0; k < 5; k++) {
          coeff->xesu[i][j][k] = *(a + 55 * 5 * i + 5 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 114; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // ies(10) & xes(7,61,2)
  if ((what_to_read & kGetXes) == kGetXes) {
    // Create the ies array
    coeff->ies = (int*)std::malloc(10 * sizeof(int));
    // Create the xes array
    coeff->xes = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xes[n] = (double**)std::malloc(61 * sizeof(double*));
      for (m = 0; m < 61; m++) {
        coeff->xes[n][m] = (double*)std::malloc(7 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(7 * 61 * 2 * sizeof(double));

    // Read the line "ies(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the ies array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ies, coeff->ies + 1,
                coeff->ies + 2, coeff->ies + 3, coeff->ies + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ies + 5, &coeff->ies + 6,
                coeff->ies + 7, coeff->ies + 8, &coeff->ies + 9);
    // Read the line "xes(7,61,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 170; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                a + 5 * n + 2, a + 5 * n + 3);

    // Reshape A in to the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 61; j++) {
        for (k = 0; k < 7; k++) {
          coeff->xes[i][j][k] = *(a + 61 * 7 * i + 7 * j + k);
        }
      }
    };

    // Free A
    std::free(a);
  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 175; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // iels(10) & xels(5,55,2)
  if ((what_to_read & kGetXesl) == kGetXesl) {
    // Create the iels array
    coeff->iesl = (int*)std::malloc(10 * sizeof(int));
    // Create the xels array
    coeff->xesl = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xesl[n] = (double**)std::malloc(55 * sizeof(double*));
      for (m = 0; m < 55; m++) {
        coeff->xesl[n][m] = (double*)std::malloc(5 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(5 * 55 * 2 * sizeof(double));

    // Read the line "iels(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the iels array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->iesl, coeff->iesl + 1,
                coeff->iesl + 2, coeff->iesl + 3, coeff->iesl + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->iesl + 5, &coeff->iesl + 6,
                coeff->iesl + 7, coeff->iesl + 8, &coeff->iesl + 9);
    // Read the line "xels(13,76,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 110; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    };

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 55; j++) {
        for (k = 0; k < 5; k++) {
          coeff->xesl[i][j][k] = *(a + 55 * 5 * i + 5 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 114; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // ihpo1(10) & xhpo1(13,29,2)
  if ((what_to_read & kGetXhpo1) == kGetXhpo1) {
    // Create the ihpo1 array
    coeff->ihpo1 = (int*)std::malloc(10 * sizeof(int));
    // Create the xhpo1 array
    coeff->xhpo1 = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xhpo1[n] = (double**)std::malloc(29 * sizeof(double*));
      for (m = 0; m < 29; m++) {
        coeff->xhpo1[n][m] = (double*)std::malloc(13 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(13 * 29 * 2 * sizeof(double));

    // Read the line "ihpo1(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the ihpo1 array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ihpo1, coeff->ihpo1 + 1,
                coeff->ihpo1 + 2, coeff->ihpo1 + 3, coeff->ihpo1 + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ihpo1 + 5, &coeff->ihpo1 + 6,
                coeff->ihpo1 + 7, coeff->ihpo1 + 8, &coeff->ihpo1 + 9);
    // Read the line "xhpo1(13,29,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 150; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                a + 5 * n + 2, a + 5 * n + 3);

    // Reshape A in to the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 29; j++) {
        for (k = 0; k < 13; k++) {
          coeff->xhpo1[i][j][k] = *(a + 29 * 13 * i + 13 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 155; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // ihpo2(10) & xhpo2(9,55,2)
  if ((what_to_read & kGetXhpo2) == kGetXhpo2) {
    // Create the ihpo2 array
    coeff->ihpo2 = (int*)std::malloc(10 * sizeof(int));
    // Create the xhpo2 array
    coeff->xhpo2 = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xhpo2[n] = (double**)std::malloc(55 * sizeof(double*));
      for (m = 0; m < 55; m++) {
        coeff->xhpo2[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 55 * 2 * sizeof(double));

    // Read the line "ihpo2(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the ihpo2 array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ihpo2, coeff->ihpo2 + 1,
                coeff->ihpo2 + 2, coeff->ihpo2 + 3, coeff->ihpo2 + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ihpo2 + 5, &coeff->ihpo2 + 6,
                coeff->ihpo2 + 7, coeff->ihpo2 + 8, &coeff->ihpo2 + 9);
    // Read the line "xhpo2(9,55,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 198; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    };

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 55; j++) {
        for (k = 0; k < 9; k++) {
          coeff->xhpo2[i][j][k] = *(a + 55 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);
  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 202; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // ihp(10) & xhp(9,37,2)
  if ((what_to_read & kGetXhp) == kGetXhp) {
    // Create the ihp array
    coeff->ihp = (int*)std::malloc(10 * sizeof(int));
    // Create the xhp array
    coeff->xhp = (double***)std::malloc(2 * sizeof(double**));
    for (n = 0; n < 2; n++) {
      coeff->xhp[n] = (double**)std::malloc(37 * sizeof(double*));
      for (m = 0; m < 37; m++) {
        coeff->xhp[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 37 * 2 * sizeof(double));

    // Read the line "ihp(10)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the ihp array
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ihp, coeff->ihp + 1,
                coeff->ihp + 2, coeff->ihp + 3, coeff->ihp + 4);
    std::fgets(line, 256, fp);
    std::sscanf(line, " %d %d %d %d %d\n", coeff->ihp + 5, &coeff->ihp + 6,
                coeff->ihp + 7, coeff->ihp + 8, &coeff->ihp + 9);
    // Read the line "xhp(13,76,2)"
    std::fgets(line, 256, fp);

    // Read 79 lines into the array A
    for (n = 0; n < 133; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 2; i++) {
      for (j = 0; j < 37; j++) {
        for (k = 0; k < 9; k++) {
          coeff->xhp[i][j][k] = *(a + 37 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 138; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // fakp(29,16,6)
  if ((what_to_read & kGetFakp) == kGetFakp) {
    // Create the fakp array
    coeff->fakp = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->fakp[n] = (double**)std::malloc(16 * sizeof(double*));
      for (m = 0; m < 16; m++) {
        coeff->fakp[n][m] = (double*)std::malloc(29 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(29 * 16 * 6 * sizeof(double));

    // Read the line "fakp(29,16,6)"
    std::fgets(line, 256, fp);

    // Read 556 lines into the array A
    for (n = 0; n < 556; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                a + 5 * n + 2, a + 5 * n + 3);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 16; j++) {
        for (k = 0; k < 29; k++) {
          coeff->fakp[i][j][k] = *(a + 16 * 29 * i + 29 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 558; n++) {
      std::fgets(line, 256, fp);
    }
  };

  // fakabp(2,6)
  if ((what_to_read & kGetFakabp) == kGetFakabp) {
    // Create the fakabp array
    coeff->fakabp = (double**)std::malloc(6 * sizeof(double*));
    for (m = 0; m < 6; m++) {
      coeff->fakabp[m] = (double*)std::malloc(2 * sizeof(double));
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(2 * 6 * sizeof(double));

    // Read the line "fakabp(2,6)"
    std::fgets(line, 256, fp);

    // Read 2 lines into the array A
    for (n = 0; n < 2; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf\n", a + 5 * n, a + 5 * n + 1);

    // Reshape A into the Coeff structure
    for (j = 0; j < 6; j++) {
      for (k = 0; k < 2; k++) {
        coeff->fakabp[j][k] = *(a + 2 * j + k);
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 4; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // dud(5,12,5)
  if ((what_to_read & kGetDud) == kGetDud) {
    // Create the dud array
    coeff->dud = (double***)std::malloc(5 * sizeof(double**));
    for (n = 0; n < 5; n++) {
      coeff->dud[n] = (double**)std::malloc(12 * sizeof(double*));
      for (m = 0; m < 12; m++) {
        coeff->dud[n][m] = (double*)std::malloc(5 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(5 * 12 * 5 * sizeof(double));

    // Read the line "dud(5,12,5)"
    std::fgets(line, 256, fp);

    // Read 60 lines into the array A
    for (n = 0; n < 60; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    };

    // Reshape A into the Coeff structure
    for (i = 0; i < 5; i++) {
      for (j = 0; j < 12; j++) {
        for (k = 0; k < 5; k++) {
          coeff->dud[i][j][k] = *(a + 5 * 12 * i + 5 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 61; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // fam(14,12)
  if ((what_to_read & kGetFam) == kGetFam) {
    // Create the fam array
    coeff->fam = (double**)std::malloc(12 * sizeof(double*));
    for (m = 0; m < 12; m++) {
      coeff->fam[m] = (double*)std::malloc(14 * sizeof(double));
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(12 * 14 * sizeof(double));

    // Read the line "fam(14,12)"
    std::fgets(line, 256, fp);

    // Read 33 lines into the array A
    for (n = 0; n < 33; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                a + 5 * n + 2);

    // Reshape A into the Coeff structure
    for (j = 0; j < 12; j++) {
      for (k = 0; k < 14; k++) {
        coeff->fam[j][k] = *(a + 14 * j + k);
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 35; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // sys1(9,16,6)
  if ((what_to_read & kGetSys1) == kGetSys1) {
    // Create the sys1 array
    coeff->sys1 = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->sys1[n] = (double**)std::malloc(16 * sizeof(double*));
      for (m = 0; m < 16; m++) {
        coeff->sys1[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 16 * 6 * sizeof(double));

    // Read the line "sys1(9,16,6)"
    std::fgets(line, 256, fp);

    // Read 172 lines into the array A
    for (n = 0; n < 172; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                a + 5 * n + 2, a + 5 * n + 3);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 16; j++) {
        for (k = 0; k < 9; k++) {
          coeff->sys1[i][j][k] = *(a + 16 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 174; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // sys2(9,16,6)
  if ((what_to_read & kGetSys2) == kGetSys2) {
    // Create the sys2 array
    coeff->sys2 = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->sys2[n] = (double**)std::malloc(16 * sizeof(double*));
      for (m = 0; m < 16; m++) {
        coeff->sys2[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 16 * 6 * sizeof(double));

    // Read the line "sys2(9,16,6)"
    std::fgets(line, 256, fp);

    // Read 172 lines into the array A
    for (n = 0; n < 172; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                a + 5 * n + 2, a + 5 * n + 3);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 16; j++) {
        for (k = 0; k < 9; k++) {
          coeff->sys2[i][j][k] = *(a + 16 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 174; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // perr(9,4,6)
  if ((what_to_read & kGetPerr) == kGetPerr) {
    // Create the perr array
    coeff->perr = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->perr[n] = (double**)std::malloc(4 * sizeof(double*));
      for (m = 0; m < 4; m++) {
        coeff->perr[n][m] = (double*)std::malloc(9 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(9 * 4 * 6 * sizeof(double));

    // Read the line "perr(9,4,6)"
    std::fgets(line, 256, fp);

    // Read 43 lines into the array A
    for (n = 0; n < 43; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 4; j++) {
        for (k = 0; k < 9; k++) {
          coeff->perr[i][j][k] = *(a + 4 * 9 * i + 9 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 45; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // f2d(16,6,6)
  if ((what_to_read & kGetF2d) == kGetF2d) {
    // Create the f2d array
    coeff->f2d = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->f2d[n] = (double**)std::malloc(6 * sizeof(double*));
      for (m = 0; m < 6; m++) {
        coeff->f2d[n][m] = (double*)std::malloc(16 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(6 * 16 * 6 * sizeof(double));

    // Read the line "f2d(16,6,6)"
    std::fgets(line, 256, fp);

    // Read 115 lines into the array A
    for (n = 0; n < 115; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 6; j++) {
        for (k = 0; k < 16; k++) {
          coeff->f2d[i][j][k] = *(a + 6 * 16 * i + 16 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 117; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // pko(8,7,6)
  if ((what_to_read & kGetPko) == kGetPko) {
    // Create the pko array
    coeff->pko = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->pko[n] = (double**)std::malloc(7 * sizeof(double*));
      for (m = 0; m < 7; m++) {
        coeff->pko[n][m] = (double*)std::malloc(8 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(8 * 7 * 6 * sizeof(double));

    // Read the line "pko(8,7,6)"
    std::fgets(line, 256, fp);

    // Read 67 lines into the array A
    for (n = 0; n < 67; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 7; j++) {
        for (k = 0; k < 8; k++) {
          coeff->pko[i][j][k] = *(a + 7 * 8 * i + 8 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 69; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // slp(8,7,6)
  if ((what_to_read & kGetSlp) == kGetSlp) {
    // Create the slp array
    coeff->slp = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->slp[n] = (double**)std::malloc(7 * sizeof(double*));
      for (m = 0; m < 7; m++) {
        coeff->slp[n][m] = (double*)std::malloc(8 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(8 * 7 * 6 * sizeof(double));

    // Read the line "slp(8,7,6)"
    std::fgets(line, 256, fp);

    // Read 67 lines into the array A
    for (n = 0; n < 67; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 7; j++) {
        for (k = 0; k < 8; k++) {
          coeff->slp[i][j][k] = *(a + 7 * 8 * i + 8 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 69; n++) {
      std::fgets(line, 256, fp);
    }
  }
  // ccr(8,7,6)
  if ((what_to_read & kGetCcr) == kGetCcr) {
    // Create the ccr array
    coeff->ccr = (double***)std::malloc(6 * sizeof(double**));
    for (n = 0; n < 6; n++) {
      coeff->ccr[n] = (double**)std::malloc(7 * sizeof(double*));
      for (m = 0; m < 7; m++) {
        coeff->ccr[n][m] = (double*)std::malloc(8 * sizeof(double));
      }
    };

    // Allocate the array A that will allow for reshaping
    a = (double*)std::malloc(8 * 7 * 6 * sizeof(double));

    // Read the line "ccr(8,7,6)"
    std::fgets(line, 256, fp);

    // Read 67 lines into the array A
    for (n = 0; n < 67; n++) {
      std::fgets(line, 256, fp);
      std::sscanf(line, " %lf %lf %lf %lf %lf\n", a + 5 * n, a + 5 * n + 1,
                  a + 5 * n + 2, a + 5 * n + 3, a + 5 * n + 4);
    }
    // Read the last partial line
    std::fgets(line, 256, fp);
    std::sscanf(line, " %lf\n", a + 5 * n);

    // Reshape A into the Coeff structure
    for (i = 0; i < 6; i++) {
      for (j = 0; j < 7; j++) {
        for (k = 0; k < 8; k++) {
          coeff->ccr[i][j][k] = *(a + 7 * 8 * i + 8 * j + k);
        }
      }
    };

    // Free A
    std::free(a);

  } else {  // This data is not desired
    // Move to the next block
    for (n = 0; n < 69; n++) {
      std::fgets(line, 256, fp);
    }
  };

  //

  // Clean up;
  std::fclose(fp);

  return;
};

// FreeCoeffArrays() - Frees the memory
//
//   INPUT
//     struct IonoCoeff *Coeff
//
//   OUTPUT
//     struct IonoCoeff *Coeff
void FreeCoeffArrays(struct IonoCoeff* coeff) {
  std::strcpy(coeff->name, "Free");
  if (coeff->if2 != nullptr) std::free(coeff->if2);
  if (coeff->xf2 != nullptr) std::free(coeff->xf2);
  if (coeff->ifm3 != nullptr) std::free(coeff->ifm3);
  if (coeff->xfm3 != nullptr) std::free(coeff->xfm3);
  if (coeff->ie != nullptr) std::free(coeff->ie);
  if (coeff->xe != nullptr) std::free(coeff->xe);
  if (coeff->iesu != nullptr) std::free(coeff->iesu);
  if (coeff->xesu != nullptr) std::free(coeff->xesu);
  if (coeff->ies != nullptr) std::free(coeff->ies);
  if (coeff->xes != nullptr) std::free(coeff->xes);
  if (coeff->iesl != nullptr) std::free(coeff->iesl);
  if (coeff->xesl != nullptr) std::free(coeff->xesl);
  if (coeff->ihpo1 != nullptr) std::free(coeff->ihpo1);
  if (coeff->xhpo1 != nullptr) std::free(coeff->xhpo1);
  if (coeff->ihpo2 != nullptr) std::free(coeff->ihpo2);
  if (coeff->xhpo2 != nullptr) std::free(coeff->xhpo2);
  if (coeff->ihp != nullptr) std::free(coeff->ihp);
  if (coeff->xhp != nullptr) std::free(coeff->xhp);
  if (coeff->fakp != nullptr) std::free(coeff->fakp);
  if (coeff->fakabp != nullptr) std::free(coeff->fakabp);
  if (coeff->dud != nullptr) std::free(coeff->dud);
  if (coeff->fam != nullptr) std::free(coeff->fam);
  if (coeff->sys1 != nullptr) std::free(coeff->sys1);
  if (coeff->sys2 != nullptr) std::free(coeff->sys2);
  if (coeff->perr != nullptr) std::free(coeff->perr);
  if (coeff->f2d != nullptr) std::free(coeff->f2d);
  if (coeff->pko != nullptr) std::free(coeff->pko);
  if (coeff->slp != nullptr) std::free(coeff->slp);
  if (coeff->ccr != nullptr) std::free(coeff->ccr);

  return;
};
void NullCoeffArrays(struct IonoCoeff* coeff) {
  // NullCoeffArrays() - initializes the structure IonoCoeff
  //
  //   INPUT
  //     struct IonoCoeff *Coeff
  //
  //   OUTPUT
  //     struct IonoCoeff *Coeff

  std::strcpy(coeff->name, "NULL");
  coeff->if2 = nullptr;
  coeff->xf2 = nullptr;
  coeff->ifm3 = nullptr;
  coeff->xfm3 = nullptr;
  coeff->ie = nullptr;
  coeff->xe = nullptr;
  coeff->iesu = nullptr;
  coeff->xesu = nullptr;
  coeff->ies = nullptr;
  coeff->xes = nullptr;
  coeff->iesl = nullptr;
  coeff->xesl = nullptr;
  coeff->ihpo1 = nullptr;
  coeff->xhpo1 = nullptr;
  coeff->ihpo2 = nullptr;
  coeff->xhpo2 = nullptr;
  coeff->ihp = nullptr;
  coeff->xhp = nullptr;
  coeff->fakp = nullptr;
  coeff->fakabp = nullptr;
  coeff->dud = nullptr;
  coeff->fam = nullptr;
  coeff->sys1 = nullptr;
  coeff->sys2 = nullptr;
  coeff->perr = nullptr;
  coeff->f2d = nullptr;
  coeff->pko = nullptr;
  coeff->slp = nullptr;
  coeff->ccr = nullptr;

  return;
};