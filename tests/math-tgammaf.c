// <math.h> float: tgammaf.
#include "math-test.h"

static const fcase fcases[] = {
  F1(tgammaf, 0x1.0000000000000p-1f, 0x1.c5bf880000000p+0f),
  F1(tgammaf, 0x1.4000000000000p+2f, 0x1.8000000000000p+4f),
  F1(tgammaf, 0x1.5000000000000p+3f, 0x1.14ade80000000p+20f),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(NULL, 0, fcases, sizeof fcases / sizeof fcases[0]));
  return summary();
}
