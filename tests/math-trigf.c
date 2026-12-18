// <math.h> float: sinf, cosf, tanf, asinf, acosf, atanf, atan2f, sinhf, coshf, tanhf.
#include "math-test.h"

static const fcase fcases[] = {
  F1(sinf, 0x1.0000000000000p-1f, 0x1.eaee880000000p-2f),
  F1(sinf, -0x1.0000000000000p+1f, -0x1.d18f6e0000000p-1f),
  F1(sinf, 0x1.9000000000000p+6f, -0x1.03425c0000000p-1f),
  F1(sinf, 0x1.12e0be0000000p-30f, 0x1.12e0be0000000p-30f),
  F1(cosf, 0x1.0000000000000p-1f, 0x1.c152800000000p-1f),
  F1(cosf, 0x1.8000000000000p+1f, -0x1.fae04c0000000p-1f),
  F1(cosf, -0x1.9000000000000p+6f, 0x1.b981dc0000000p-1f),
  F1(tanf, 0x1.0000000000000p-2f, 0x1.05785a0000000p-2f),
  F1(tanf, 0x1.8000000000000p+0f, 0x1.c33ed60000000p+3f),
  F1(tanf, -0x1.6666660000000p-1f, -0x1.af406c0000000p-1f),
  F1(asinf, 0x1.0000000000000p-1f, 0x1.0c15240000000p-1f),
  F1(asinf, -0x1.fae1480000000p-1f, -0x1.6de3c80000000p+0f),
  F1(acosf, 0x1.0000000000000p-1f, 0x1.0c15240000000p+0f),
  F1(acosf, -0x1.3333340000000p-2f, 0x1.e0200c0000000p+0f),
  F1(atanf, 0x1.0000000000000p+1f, 0x1.1b6e1a0000000p+0f),
  F1(atanf, -0x1.86a0000000000p+16f, -0x1.921f0e0000000p+0f),
  F1(sinhf, 0x1.8000000000000p+0f, 0x1.108c3a0000000p+1f),
  F1(sinhf, -0x1.0624de0000000p-10f, -0x1.0624e00000000p-10f),
  F1(coshf, 0x1.0000000000000p+1f, 0x1.e18fa20000000p+1f),
  F1(tanhf, 0x1.0000000000000p-1f, 0x1.d9353e0000000p-2f),
  F1(tanhf, -0x1.4000000000000p+3f, -0x1.0000000000000p+0f),
  F2(atan2f, 0x1.0000000000000p+0f, -0x1.0000000000000p+0f, 0x1.2d97c80000000p+1f),
  F2(atan2f, -0x1.0000000000000p+1f, 0x1.0000000000000p-1f, -0x1.5368ca0000000p+0f),
};

int main(void) {
  printf("table: %u cases\n",
         run_tables(NULL, 0, fcases, sizeof fcases / sizeof fcases[0]));
  return summary();
}
