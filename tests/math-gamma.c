// <math.h> double: lgamma, tgamma.
#include "math-test.h"

static const dcase dcases[] = {
  C1(lgamma, 0x1.0000000000000p-1, 0x1.250d048e7a1bdp-1),
  C1(lgamma, 0x1.4000000000000p+3, 0x1.99a8921a7f7d0p+3),
  C1(tgamma, 0x1.0000000000000p-1, 0x1.c5bf891b4ef6bp+0),
  C1(tgamma, 0x1.4000000000000p+2, 0x1.8000000000000p+4),
  C1(tgamma, 0x1.5000000000000p+3, 0x1.14ade639225c9p+20),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(dcases, sizeof dcases / sizeof dcases[0], NULL, 0));
  return summary();
}
