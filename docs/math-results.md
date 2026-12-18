# Math library results

These are the results of `tools/math-check.py -n 60` (60 random inputs for
each function) with the SDK and clang-retro/llvm of December 2026. ULP is
a unit in the last place. The reference is glibc. The cycles are 6502
cycles in `mos-sim`, for a program built with `-Os`. Refer to
[math.md](math.md) for the method.

| Function | Largest error (ULP) | Results over 1 ULP | Cycles for each call |
|---|--:|--:|--:|
| `sin` | 0 | 0/60 | 273,423 |
| `sinf` | 1 | 0/60 | 52,822 |
| `cos` | 1 | 0/60 | 301,015 |
| `cosf` | 1 | 0/60 | 52,496 |
| `tan` | 0 | 0/60 | 538,358 |
| `tanf` | 0 | 0/60 | 55,377 |
| `asin` | 1 | 0/60 | 465,128 |
| `asinf` | 1 | 0/60 | 30,481 |
| `acos` | 1 | 0/60 | 494,701 |
| `acosf` | 0 | 0/60 | 31,675 |
| `atan` | 0 | 0/60 | 449,401 |
| `atanf` | 0 | 0/60 | 31,510 |
| `atan2` | 1 | 0/60 | 567,111 |
| `atan2f` | 0 | 0/60 | 34,411 |
| `sinh` | 0 | 0/60 | 615,593 |
| `sinhf` | 0 | 0/60 | 38,366 |
| `cosh` | 1 | 0/60 | 530,031 |
| `coshf` | 1 | 0/60 | 30,621 |
| `tanh` | 0 | 0/60 | 596,239 |
| `tanhf` | 0 | 0/60 | 34,692 |
| `asinh` | 1 | 0/60 | 602,749 |
| `asinhf` | 1 | 0/60 | 39,369 |
| `acosh` | 0 | 0/60 | 332,952 |
| `acoshf` | 1 | 0/60 | 28,793 |
| `atanh` | 0 | 0/60 | 589,605 |
| `atanhf` | 0 | 0/60 | 28,840 |
| `exp` | 1 | 0/60 | 352,447 |
| `expf` | 1 | 0/60 | 24,307 |
| `exp2` | 1 | 0/60 | 602,967 |
| `exp2f` | 1 | 0/60 | 54,289 |
| `expm1` | 0 | 0/60 | 453,904 |
| `expm1f` | 0 | 0/60 | 31,276 |
| `log` | 1 | 0/60 | 425,267 |
| `logf` | 1 | 0/60 | 30,867 |
| `log10` | 0 | 0/60 | 468,668 |
| `log10f` | 0 | 0/60 | 36,302 |
| `log2` | 1 | 0/60 | 534,084 |
| `log2f` | 1 | 0/60 | 32,491 |
| `log1p` | 0 | 0/60 | 447,624 |
| `log1pf` | 0 | 0/60 | 24,415 |
| `pow` | 0 | 0/60 | 1,142,929 |
| `powf` | 1 | 0/60 | 88,118 |
| `sqrt` | 0 | 0/60 | 28,097 |
| `sqrtf` | 0 | 0/60 | 8,341 |
| `cbrt` | 2 | 5/60 | 632,362 |
| `cbrtf` | 1 | 0/60 | 27,818 |
| `hypot` | 1 | 0/60 | 113,931 |
| `hypotf` | 1 | 0/60 | 16,684 |
| `erf` | 1 | 0/60 | 810,531 |
| `erff` | 0 | 0/60 | 49,481 |
| `erfc` | 1 | 0/60 | 967,365 |
| `erfcf` | 1 | 0/60 | 53,956 |
| `lgamma` | 3 | 1/60 | 1,132,014 |
| `lgammaf` | 22 | 2/60 | 74,206 |
| `tgamma` | 41 | 21/60 | 1,208,067 |
| `tgammaf` | 2 | 1/60 | 1,158,693 |
| `fmod` | 0 | 0/60 | 2,342 |
| `fmodf` | 0 | 0/60 | 1,749 |
| `remainder` | 0 | 0/60 | 31,318 |
| `remainderf` | 0 | 0/60 | 3,368 |
| `floor` | 0 | 0/60 | 2,289 |
| `floorf` | 0 | 0/60 | 1,180 |
| `ceil` | 0 | 0/60 | 2,262 |
| `ceilf` | 0 | 0/60 | 1,264 |
| `trunc` | 0 | 0/60 | 2,100 |
| `truncf` | 0 | 0/60 | 1,108 |
| `round` | 0 | 0/60 | 1,373 |
| `roundf` | 0 | 0/60 | 738 |
| `rint` | 0 | 0/60 | 1,437 |
| `rintf` | 0 | 0/60 | 748 |
| `logb` | 0 | 0/60 | 4,008 |
| `logbf` | 0 | 0/60 | 2,044 |
| `fma` | 0 | 0/60 | 50,050 |
| `fmaf` | 0 | 0/60 | 37,741 |
| `fdim` | 0 | 0/60 | 3,615 |
| `fdimf` | 0 | 0/60 | 855 |
| `nextafter` | 0 | 0/60 | 1,803 |
| `nextafterf` | 0 | 0/60 | 1,190 |
| `copysign` | 0 | 0/60 | 132 |
| `copysignf` | 0 | 0/60 | 72 |
