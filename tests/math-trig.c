// <math.h> double: sin, cos, tan.
#include "math-test.h"

static const dcase dcases[] = {
  C1(sin, 0x1.0000000000000p-1, 0x1.eaee8744b05f0p-2),
  C1(sin, -0x1.0000000000000p+1, -0x1.d18f6ead1b446p-1),
  C1(sin, 0x1.9000000000000p+6, -0x1.03425b78c4db8p-1),
  C1(sin, 0x1.12e0be826d695p-30, 0x1.12e0be826d695p-30),
  C1(cos, 0x1.0000000000000p-1, 0x1.c1528065b7d50p-1),
  C1(cos, 0x1.8000000000000p+1, -0x1.fae04be85e5d2p-1),
  C1(cos, -0x1.9000000000000p+6, 0x1.b981dbf665fdfp-1),
  C1(tan, 0x1.0000000000000p-2, 0x1.05785a43c4c56p-2),
  C1(tan, 0x1.8000000000000p+0, 0x1.c33ed50b88777p+3),
  C1(tan, -0x1.6666666666666p-1, -0x1.af406c2fc78aep-1),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(dcases, sizeof dcases / sizeof dcases[0], NULL, 0));
  return summary();
}
