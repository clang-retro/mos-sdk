// <math.h> double: asin, acos, atan, atan2, sinh, cosh, tanh.
#include "math-test.h"

static const dcase dcases[] = {
  C1(asin, 0x1.0000000000000p-1, 0x1.0c152382d7366p-1),
  C1(asin, -0x1.fae147ae147aep-1, -0x1.6de3c6f33d51dp+0),
  C1(acos, 0x1.0000000000000p-1, 0x1.0c152382d7366p+0),
  C1(acos, -0x1.3333333333333p-2, 0x1.e0200bbc96ad8p+0),
  C1(atan, 0x1.0000000000000p+1, 0x1.1b6e192ebbe44p+0),
  C1(atan, -0x1.86a0000000000p+16, -0x1.921f0d7e968a8p+0),
  C1(sinh, 0x1.8000000000000p+0, 0x1.108c3aabd6a60p+1),
  C1(sinh, -0x1.0624dd2f1a9fcp-10, -0x1.0624e00c1c9e3p-10),
  C1(cosh, 0x1.0000000000000p+1, 0x1.e18fa0df2d9bcp+1),
  C1(tanh, 0x1.0000000000000p-1, 0x1.d9353d7568af3p-2),
  C1(tanh, -0x1.4000000000000p+3, -0x1.ffffffdc96f35p-1),
  C2(atan2, 0x1.0000000000000p+0, -0x1.0000000000000p+0, 0x1.2d97c7f3321d2p+1),
  C2(atan2, -0x1.0000000000000p+1, 0x1.0000000000000p-1, -0x1.5368c951e9cfdp+0),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(dcases, sizeof dcases / sizeof dcases[0], NULL, 0));
  return summary();
}
