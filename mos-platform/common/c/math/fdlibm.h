// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Internal header of the 6502 math library.
//
// The transcendental functions in this directory come from the fdlibm
// sources of picolibc (the files with the Sun Microsystems notice). They
// include "fdlibm.h" and "math_config.h". This header gives them the macros
// and the helpers that they use, for the 6502: IEEE 754 binary32 float and
// binary64 double, little-endian, no floating-point exceptions and only the
// round-to-nearest mode. long double has the same format as double.
//
// The functions that the C library defines with C++ templates (math.cc)
// do not use this header.

#ifndef _MOS_FDLIBM_H_
#define _MOS_FDLIBM_H_

#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Select the fdlibm algorithms of picolibc. They are small and they do all
// arithmetic in the type of the function.
#define _NEED_FLOAT64 1
#define __OBSOLETE_MATH_DOUBLE 1
#define __OBSOLETE_MATH_FLOAT 1
#define __IEEE_LITTLE_ENDIAN 1
#define WANT_ERRNO 1

typedef double __float64;
typedef int32_t __int32_t;
typedef uint32_t __uint32_t;
typedef int64_t __int64_t;
typedef uint64_t __uint64_t;

#define _F_64(x) x
#define _NAME_64(x) x
#define _FLOAT64_MIN DBL_MIN
#define _FLOAT64_MAX DBL_MAX

#ifndef __always_inline
#define __always_inline inline __attribute__((__always_inline__))
#endif
#define HIDDEN

// picolibc names the binary64 functions NAME64. On the 6502 they are the
// double functions.
#define acos64 acos
#define acosh64 acosh
#define asin64 asin
#define asinh64 asinh
#define atan264 atan2
#define atan64 atan
#define atanh64 atanh
#define cbrt64 cbrt
#define cos64 cos
#define cosh64 cosh
#define erf64 erf
#define erfc64 erfc
#define exp264 exp2
#define exp64 exp
#define exp1064 exp10
#define expm164 expm1
#define fabs64 fabs
#define finite64 finite
#define floor64 floor
#define fmod64 fmod
#define gamma64 gamma
#define hypot64 hypot
#define lgamma64 lgamma
#define log1064 log10
#define log1p64 log1p
#define log264 log2
#define log64 log
#define logp164 logp1
#define pow64 pow
#define remainder64 remainder
#define remquo64 remquo
#define rint64 rint
#define scalbn64 scalbn
#define sin64 sin
#define sinh64 sinh
#define sqrt64 sqrt
#define tan64 tan
#define tanh64 tanh
#define tgamma64 tgamma
#define lgamma64_r lgamma_r
#define _pow64 pow
#define __signgam signgam

#define _powf powf
#define __no_builtin __attribute__((__no_builtin__))
#define __fallthrough __attribute__((__fallthrough__))
#define _M_LN2 0.693147180559945309417232121458176568
#define clang_barrier_double(x) (x)
#define clang_barrier_float(x) (x)
#define finite(x) __builtin_isfinite(x)
#define finitef(x) __builtin_isfinite(x)
#define isinff(x) __builtin_isinf(x)
#define isnanf(x) __builtin_isnan(x)

// Bit access.

/// Return the bits of the float X.
static __always_inline uint32_t asuint(float x) {
  uint32_t i;
  __builtin_memcpy(&i, &x, sizeof i);
  return i;
}

/// Return the float that has the bits I.
static __always_inline float asfloat(uint32_t i) {
  float x;
  __builtin_memcpy(&x, &i, sizeof x);
  return x;
}

/// Return the bits of the double X.
static __always_inline uint64_t asuint64(double x) {
  uint64_t i;
  __builtin_memcpy(&i, &x, sizeof i);
  return i;
}

/// Return the double that has the bits I.
static __always_inline double asfloat64(uint64_t i) {
  double x;
  __builtin_memcpy(&x, &i, sizeof x);
  return x;
}

typedef union {
  uint64_t bits;
  struct {
    uint32_t lsw;
    uint32_t msw;
  } parts;
} ieee_double_shape_type;

#define EXTRACT_WORDS(ix0, ix1, d)                                             \
  do {                                                                         \
    ieee_double_shape_type ew_u;                                               \
    ew_u.bits = asuint64(d);                                                   \
    (ix0) = ew_u.parts.msw;                                                    \
    (ix1) = ew_u.parts.lsw;                                                    \
  } while (0)

#define GET_HIGH_WORD(i, d)                                                    \
  do {                                                                         \
    ieee_double_shape_type gh_u;                                               \
    gh_u.bits = asuint64(d);                                                   \
    (i) = gh_u.parts.msw;                                                      \
  } while (0)

#define GET_LOW_WORD(i, d)                                                     \
  do {                                                                         \
    ieee_double_shape_type gl_u;                                               \
    gl_u.bits = asuint64(d);                                                   \
    (i) = gl_u.parts.lsw;                                                      \
  } while (0)

#define INSERT_WORDS(d, ix0, ix1)                                              \
  do {                                                                         \
    ieee_double_shape_type iw_u;                                               \
    iw_u.parts.msw = (ix0);                                                    \
    iw_u.parts.lsw = (ix1);                                                    \
    (d) = asfloat64(iw_u.bits);                                                \
  } while (0)

#define SET_HIGH_WORD(d, v)                                                    \
  do {                                                                         \
    ieee_double_shape_type sh_u;                                               \
    sh_u.bits = asuint64(d);                                                   \
    sh_u.parts.msw = (v);                                                      \
    (d) = asfloat64(sh_u.bits);                                                \
  } while (0)

#define SET_LOW_WORD(d, v)                                                     \
  do {                                                                         \
    ieee_double_shape_type sl_u;                                               \
    sl_u.bits = asuint64(d);                                                   \
    sl_u.parts.lsw = (v);                                                      \
    (d) = asfloat64(sl_u.bits);                                                \
  } while (0)

#define GET_FLOAT_WORD(i, d) ((i) = asuint(d))
#define SET_FLOAT_WORD(d, i) ((d) = asfloat(i))

// Classification of the bits of a positive float.
#define FLT_UWORD_IS_FINITE(x) ((x) < 0x7f800000L)
#define FLT_UWORD_IS_NAN(x) ((x) > 0x7f800000L)
#define FLT_UWORD_IS_INFINITE(x) ((x) == 0x7f800000L)
#define FLT_UWORD_MAX 0x7f7fffffL
#define FLT_UWORD_EXP_MAX 0x43000000
#define FLT_UWORD_LOG_MAX 0x42b17217
#define FLT_UWORD_LOG_2MAX 0x42b2d4fc
#define FLT_UWORD_HALF_MAX (FLT_UWORD_MAX - (1L << 23))
#define FLT_LARGEST_EXP (FLT_UWORD_MAX >> 23)
#define FLT_UWORD_IS_ZERO(x) ((x) == 0)
#define FLT_UWORD_IS_SUBNORMAL(x) ((x) < 0x00800000L)
#define FLT_UWORD_MIN 0x00000001
#define FLT_UWORD_EXP_MIN 0x43160000
#define FLT_UWORD_LOG_MIN 0x42cff1b5
#define FLT_SMALLEST_EXP -22
#define HUGE ((float)3.40282346638528860e+38)
#define X_TLOSS 1.41484755040568800000e+16

// Only round-to-nearest is available.
#define FE_DECL_ROUND(v)
#define __is_nearest(r) 1
#define __is_upward(r) 0
#define __is_downward(r) 0
#define __is_towardzero(r) 0

// Shifts. On the 6502, a right shift of a negative integer is arithmetic.
#define lsl(x, s) ((__typeof(x))((unsigned long long)(x) << (s)))
#define asr(x, s) ((x) >> (s))

// There are no floating-point exceptions to raise. These keep the
// expression and its type.
#define force_eval(x) ((void)(x))
#define force_evalf(x) ((void)(x))
#define force_eval_float64(x) ((void)(x))
#define opt_barrier_double(x) (x)
#define opt_barrier_float(x) (x)
#define opt_barrier_float64(x) (x)

// Kernels of the trigonometric functions.
int32_t __rem_pio2(double, double *);
double __kernel_sin(double, double, int);
double __kernel_cos(double, double);
double __kernel_tan(double, double, int);
int __kernel_rem_pio2(double *, double *, int, int, int, const int32_t *);
int __rem_pio2f(float, float *);
float __kernel_sinf(float, float, int);
float __kernel_cosf(float, float);
float __kernel_tanf(float, float, int);

// Error helpers (math.cc). Each sets errno when C requires it and returns
// the result of the function.
double __math_oflow(uint32_t sign);
double __math_uflow(uint32_t sign);
double __math_may_uflow(uint32_t sign);
double __math_divzero(uint32_t sign);
double __math_invalid(double x);
double __math_check_oflow(double x);
double __math_check_uflow(double x);
float __math_oflowf(uint32_t sign);
float __math_uflowf(uint32_t sign);
float __math_may_uflowf(uint32_t sign);
float __math_divzerof(uint32_t sign);
float __math_invalidf(float x);
float __math_check_oflowf(float x);
float __math_check_uflowf(float x);
#define check_oflow(x) __math_check_oflow(x)
#define check_uflow(x) __math_check_uflow(x)
#define check_oflowf(x) __math_check_oflowf(x)
#define check_uflowf(x) __math_check_uflowf(x)
#define __math_inexact(x) (x)
#define __math_inexactf(x) (x)

// Without floating-point exceptions, there are no signaling NaNs to find.
#define issignaling(x) 0
#define issignaling64_inline(x) 0
#define issignalingf_inline(x) 0

double __math_lgamma_r(double, int *, int *);
float __math_lgammaf_r(float, int *, int *);
double lgamma_r(double, int *);
float lgammaf_r(float, int *);

// long double has the format of double. Each _MATH_ALIAS_d_* line makes
// the long double function NAMEl call the double function NAME. NAMEl is
// weak, so that a program can define its own NAMEl and still use NAME. The C
// library has no other names (_Float64 or _Float32) to make.
#define _MATH_ALIAS_d_d(name)                                                  \
  __attribute__((weak)) long double name##l(long double x) { return name(x); }
#define _MATH_ALIAS_d_dd(name)                                                 \
  __attribute__((weak)) long double name##l(long double x, long double y) {    \
    return name(x, y);                                                         \
  }
#define _MATH_ALIAS_d_ddI(name)                                                \
  __attribute__((weak)) long double name##l(long double x, long double y,      \
                                            int *q) {                          \
    return name(x, y, q);                                                      \
  }
#define _MATH_ALIAS_d_dI(name)
#define _MATH_ALIAS_f_f(name)
#define _MATH_ALIAS_f_fI(name)
#define _MATH_ALIAS_f_ff(name)
#define _MATH_ALIAS_f_ffI(name)

#ifdef __cplusplus
}
#endif

#endif // not _MOS_FDLIBM_H_
