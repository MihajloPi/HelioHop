#ifndef ITURHFPROP_READ_COEFF_READ_COEFF_H_
#define ITURHFPROP_READ_COEFF_READ_COEFF_H_

inline constexpr int kGetXf2 = 1;        // foF2
inline constexpr int kGetXfm3 = 2;       // M(3000)F2
inline constexpr int kGetXe = 4;         // foE
inline constexpr int kGetXesu = 8;       // foE 10%
inline constexpr int kGetXes = 16;       // foE 50%
inline constexpr int kGetXesl = 32;      // foE 90%
inline constexpr int kGetXhpo1 = 64;     // h'F, F2 (Used in ITS78)
inline constexpr int kGetXhpo2 = 128;    // h'F, F2 (Used in P.1239)
inline constexpr int kGetXhp = 256;      // h'F
inline constexpr int kGetFakp = 512;     // Atmospheric parameter
inline constexpr int kGetFakabp = 1024;  // Atmospheric parameter
inline constexpr int kGetDud = 2048;     // Atmospheric parameter
inline constexpr int kGetFam = 4096;     // Atmospheric parameter
inline constexpr int kGetSys1 = 8192;    // sys1() (Used in ITS78)
inline constexpr int kGetSys2 = 16384;   // sys2() (Used in REC533)
inline constexpr int kGetPerr = 32768;   //
inline constexpr int kGetF2d = 65536;    // MUF statistics
inline constexpr int kGetPko = 131072;   // MUF statistics
inline constexpr int kGetSlp = 262144;   // MUF statistics
inline constexpr int kGetCcr = 524288;   // MUF statistics

struct IonoCoeff {
  char name[256];   // File header name
                    // Variable name line
  int* if2;         // if2(10)         3 -    4
  double*** xf2;    // xf2(13,76,2)      6 -  401
  int* ifm3;        // ifm3(10)      403 -  404
  double*** xfm3;   // xfm3(9,49,2)    406 -  582
  int* ie;          // ie(10)      584 -  585
  double*** xe;     // xe(9,22,2)    587 -  666
  int* iesu;        // iesu(10)      668 -  669
  double*** xesu;   // xesu(5,55,2)    671 -  780
  int* ies;         // ies(10)       782 -  783
  double*** xes;    // xes(7,61,2)     785 -  955
  int* iesl;        // iesl(10)      957 -  958
  double*** xesl;   // xesl(5,55,2)    960 - 1069
  int* ihpo1;       // ihpo1(10)    1071 - 1072
  double*** xhpo1;  // xhpo1(13,29,2) 1074 - 1224
  int* ihpo2;       // ihpo2(10)    1226 - 1227
  double*** xhpo2;  // xhpo2(9,55,2)  1229 - 1426
  int* ihp;         // ihp(10)      1428 - 1429
  double*** xhp;    // xhp(9,37,2)    1431 - 1564
  double*** fakp;   // fakp(29,16,6)  1566 - 2122
  double** fakabp;  // fakabp(2,6)    2124 - 2126
  double*** dud;    // dud(5,12,5)    2128 - 2187
  double** fam;     // fam(14,12)   2189 - 2222
  double*** sys1;   // sys1(9,16,6)   2224 - 2396
  double*** sys2;   // sys2(9,16,6)   2398 - 2570
  double*** perr;   // perr(9,4,6)    2572 - 2615
  double*** f2d;    // f2d(16,6,6)    2617 - 2732
  double*** pko;    // pko(8,7,6)   2734 - 2801
  double*** slp;    // slp(8,7,6)   2803 - 2870
  double*** ccr;    // ccr(8,7,6)   2872 - 2939
};

// read_coeff.cpp prototypes
void ReadCoeff(struct IonoCoeff* coeff, int month, long what_to_read);
void FreeCoeffArrays(struct IonoCoeff* coeff);
void NullCoeffArrays(struct IonoCoeff* coeff);

#endif  // ITURHFPROP_READ_COEFF_READ_COEFF_H_
