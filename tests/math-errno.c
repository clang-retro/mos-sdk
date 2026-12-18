// <math.h> errno, classification and long double, and <fenv.h>.
#include <fenv.h>

#include "math-test.h"

int main(void) {
  // Errors in errno.
  errno = 0;
  check(isnan(log(-1.0)) && errno == EDOM, "log(-1) EDOM");
  errno = 0;
  check(log(0.0) == -INFINITY && errno == ERANGE, "log(0) ERANGE");
  errno = 0;
  check(exp(1000.0) == INFINITY && errno == ERANGE, "exp(1000) ERANGE");
  errno = 0;
  check(isnan(sqrtf(-1.0f)) && errno == EDOM, "sqrtf(-1) EDOM");
  errno = 0;
  check(isinf(pow(0.0, -1.0)) && errno == ERANGE, "pow(0,-1) ERANGE");
  errno = 0;
  check(isnan(acos(2.0)) && errno == EDOM, "acos(2) EDOM");

  // Classification.
  check(fpclassify(1.0) == FP_NORMAL && fpclassify(0.0f) == FP_ZERO &&
            fpclassify(1e-310) == FP_SUBNORMAL &&
            fpclassify(INFINITY) == FP_INFINITE && fpclassify(NAN) == FP_NAN,
        "fpclassify");
  check(signbit(-0.0) && !signbit(0.0f) && isunordered(NAN, 1.0) &&
            isless(1.0, 2.0) && islessgreater(1.0f, 2.0f),
        "signbit and comparisons");

  check(dulps((double)expl(1.0L), exp(1.0)) <= 1 &&
            powl(2.0L, 10.0L) == 1024.0L,
        "long double");

  // <fenv.h>
  check(fegetround() == FE_TONEAREST && fesetround(FE_TONEAREST) == 0,
        "fegetround and fesetround");
  check(feclearexcept(FE_ALL_EXCEPT) == 0 && fetestexcept(FE_ALL_EXCEPT) == 0,
        "feclearexcept and fetestexcept");
  fenv_t env;
  check(fegetenv(&env) == 0 && fesetenv(&env) == 0 && fesetenv(FE_DFL_ENV) == 0,
        "fegetenv and fesetenv");

  return summary();
}
