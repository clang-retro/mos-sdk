// <math.h>: the functions that change the bits of the number.
#include "math-test.h"

int main(void) {
  // The other functions.
  int e;
  double ip;
  check(frexp(48.0, &e) == 0.75 && e == 6, "frexp");
  check(frexpf(1e-40f, &e) != 0 && e == -132, "frexpf subnormal");
  check(ldexp(0.75, 6) == 48.0 && ldexp(1.0, -1074) == 0x1p-1074, "ldexp");
  check(scalbnf(1.0f, 128) == INFINITY, "scalbnf overflow");
  check(ilogb(1000.0) == 9 && ilogbl(0x1p-1070L) == -1070, "ilogb");
  check(modf(-3.75, &ip) == -0.75 && ip == -3.0, "modf");
  check(lround(-2.5) == -3 && lrintf(2.5f) == 2 &&
            llround(1e15) == 1000000000000000LL,
        "lround and lrint");
  int q;
  check(remquo(29.0, 3.0, &q) == -1.0 && (q & 7) == 2, "remquo");
  check(nexttowardf(1.0f, 2.0L) == 1.0f + 0x1p-23f, "nexttowardf");
  check(isnan(nan("")) && isnan(nanf("")), "nan");

  return summary();
}
