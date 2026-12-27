# Math library

The SDK has all functions of the C11 `<math.h>` for `float`, `double` and
`long double`. This page tells you how the library works, how accurate
and how fast it is, and how to test it. The measured results for each
function are in [math-results.md](math-results.md).

## Number formats

- `float` is IEEE 754 binary32.
- `double` and `long double` are IEEE 754 binary64. Each `long double`
  function calls the `double` function.
- The compiler does the arithmetic in software (compiler-rt). The
  arithmetic rounds to nearest. It does not raise exceptions.
- The functions report errors in `errno` only. `math_errhandling` is
  `MATH_ERRNO`. `<fenv.h>` has only the `FE_TONEAREST` mode and no
  exception flags.

## Sources

| Part | Source | Files |
|---|---|---|
| Trigonometric, hyperbolic, exponential, logarithmic, power, error and gamma functions, `sqrt`, `cbrt`, `hypot`, `fmod`, `remainder`, `remquo` | The fdlibm sources of [picolibc](https://github.com/clang-retro/picolibc) (Sun Microsystems license) | `mos-platform/common/c/math/s_*.c`, `sf_*.c`, `k_*.c` |
| Rounding, exponents, `fma`, `nextafter` and the other functions that change the bits of a number; the argument reduction of the `float` trigonometric functions; `lgamma`, `sincos` | Written for the SDK: one C++ template for `float` and `double` | `mos-platform/common/c/math/math.cc` |
| `strtod`, `strtof`, `strtold`, `atof` | Written for the SDK | `mos-platform/common/c/strtod.cc` |

`math/fdlibm.h` gives the fdlibm sources the macros that they need. The
fdlibm files are the same as in picolibc, except `sf_tgamma.c`, which
calculates in `double` (refer to [Accuracy](#accuracy)). `float-bits.h` has the bit access, the
128-bit integers and the rounding that `math.cc` and `strtod.cc` share.

## Accuracy

[`tools/math-check.py`](../tools/math-check.py) compares the results
with the host C library (glibc). Most functions have an error of 1 ULP
(unit in the last place) or less. These functions can have larger errors:

| Function | Largest error that the test found |
|---|--:|
| `cbrt` | 2 ULP |
| `lgamma` | 3 ULP |
| `lgammaf` | 22 ULP, near the zeros of the function (x near -2.457) |
| `tgamma` | 41 ULP (a relative error of 1e-14) |
| `tgammaf` | 2 ULP |

`tgammaf` calculates `exp(lgamma(x))` in `double`. In `float` the error
was 60 ULP, but the function is 14 times slower in `double`.

`strtod` and `strtof` give the correctly rounded result, except for a
number that is less than about 2^-100 (relative) from a value halfway
between two numbers of the type.

## Speed and size

The 6502 does `double` arithmetic in software. Thus a `double` function
is approximately 10 times slower than the `float` function:

| Function | Cycles for each call |
|---|--:|
| `sinf`, `expf`, `logf` | 25,000 to 55,000 |
| `sin`, `exp`, `log` | 270,000 to 430,000 |
| `pow` | 1,140,000 |
| `floor`, `round`, `fmod` (integer operations only) | 700 to 2,400 |

The linker includes only the functions that a program uses. A program
that calls `sin` is approximately 35 KiB larger. A program that calls
`sinf` is approximately 11 KiB larger. Use `float` if the program must
be small or fast.

## Tests

- `tests/math-*.c` and `tests/strtod.c` run in `mos-sim` in CI. Each
  program tests some functions, because each program must fit in 64 KiB.
  The results must be in the table from glibc, with an error of 2 ULP or
  less (64 ULP for the gamma functions).
- `tools/math-check.py` is a longer test. It does not run in CI. Do it
  after a change to the math library:

      PREFIX=/path/to/toolchain tools/math-check.py [-n COUNT] [NAME...]

  It prints the largest error, the number of results with an error of
  more than 1 ULP, and the mean number of 6502 cycles for each call.
