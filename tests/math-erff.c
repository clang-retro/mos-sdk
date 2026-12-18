// <math.h> float: erff, erfcf.
#include "math-test.h"

static const fcase fcases[] = {
  F1(erff, 0x1.0000000000000p-1f, 0x1.0a7ef60000000p-1f),
  F1(erff, -0x1.8000000000000p+0f, -0x1.eea5560000000p-1f),
  F1(erfcf, 0x1.0000000000000p-1f, 0x1.eb02140000000p-2f),
  F1(erfcf, 0x1.8000000000000p+1f, 0x1.729df80000000p-16f),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(NULL, 0, fcases, sizeof fcases / sizeof fcases[0]));
  return summary();
}
