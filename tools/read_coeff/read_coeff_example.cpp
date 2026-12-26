#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "read_coeff.h"

int main() {
  struct IonoCoeff coeff;

  long what_to_read;

  // Clear the coeff structure
  NullCoeffArrays(&coeff);

  what_to_read = kGetXf2 | kGetXfm3 | kGetXe | kGetXesu | kGetXes | kGetXesl |
                 kGetXhpo1 | kGetXhpo2 | kGetXhp | kGetFakp | kGetFakabp |
                 kGetDud | kGetFam | kGetSys1 | kGetSys2 | kGetPerr | kGetF2d |
                 kGetPko | kGetSlp | kGetCcr;

  ReadCoeff(&coeff, 4, what_to_read);

  // Do something with this wonderful data.

  FreeCoeffArrays(&coeff);
};
