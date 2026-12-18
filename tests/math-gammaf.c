// <math.h> float: lgammaf.
#include "math-test.h"

static const fcase fcases[] = {
  F1(lgammaf, 0x1.0000000000000p-1f, 0x1.250d040000000p-1f),
  F1(lgammaf, 0x1.4000000000000p+3f, 0x1.99a8920000000p+3f),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(NULL, 0, fcases, sizeof fcases / sizeof fcases[0]));
  return summary();
}
