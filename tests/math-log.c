// <math.h> double: log10, log2, log1p, asinh, acosh, atanh.
#include "math-test.h"

static const dcase dcases[] = {
  C1(asinh, 0x1.8000000000000p+1, 0x1.d185b507edc0ep+0),
  C1(acosh, 0x1.4000000000000p+1, 0x1.9119c13a31bb0p+0),
  C1(atanh, 0x1.0000000000000p-1, 0x1.193ea7aad030ap-1),
  C1(log10, 0x1.f400000000000p+9, 0x1.8000000000000p+1),
  C1(log10, 0x1.0000000000000p+1, 0x1.34413509f79ffp-2),
  C1(log2, 0x1.0000000000000p+10, 0x1.4000000000000p+3),
  C1(log2, 0x1.8000000000000p+1, 0x1.95c01a39fbd68p+0),
  C1(log1p, 0x1.ad7f29abcaf48p-24, 0x1.ad7f2843813dbp-24),
  C1(log1p, 0x1.2000000000000p+3, 0x1.26bb1bbb55516p+1),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(dcases, sizeof dcases / sizeof dcases[0], NULL, 0));
  return summary();
}
