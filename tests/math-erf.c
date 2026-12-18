// <math.h> double: erf, erfc.
#include "math-test.h"

static const dcase dcases[] = {
  C1(erf, 0x1.0000000000000p-1, 0x1.0a7ef5c18edd2p-1),
  C1(erf, -0x1.8000000000000p+0, -0x1.eea5557137ae0p-1),
  C1(erfc, 0x1.0000000000000p-1, 0x1.eb02147ce245cp-2),
  C1(erfc, 0x1.8000000000000p+1, 0x1.729df65034229p-16),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(dcases, sizeof dcases / sizeof dcases[0], NULL, 0));
  return summary();
}
