// <math.h> double: exp, exp2, expm1, log.
#include "math-test.h"

static const dcase dcases[] = {
  C1(exp, 0x1.0000000000000p+0, 0x1.5bf0a8b145769p+1),
  C1(exp, -0x1.c000000000000p+1, 0x1.eec1018e4ff66p-6),
  C1(exp, 0x1.4000000000000p+4, 0x1.ceb088b68e804p+28),
  C1(exp2, 0x1.5000000000000p+3, 0x1.6a09e667f3bcdp+10),
  C1(exp2, -0x1.8000000000000p+1, 0x1.0000000000000p-3),
  C1(expm1, 0x1.4f8b588e368f1p-17, 0x1.4f8bc681cdfb6p-17),
  C1(expm1, 0x1.0000000000000p+1, 0x1.98e64b8d4ddaep+2),
  C1(log, 0x1.0000000000000p+1, 0x1.62e42fefa39efp-1),
  C1(log, 0x1.b7cdfd9d7bdbbp-34, -0x1.7069e2aa2aa5bp+4),
  C1(log, 0x1.81c8000000000p+13, 0x1.2d78e26ae18e8p+3),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(dcases, sizeof dcases / sizeof dcases[0], NULL, 0));
  return summary();
}
