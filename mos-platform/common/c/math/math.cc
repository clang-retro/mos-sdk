// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// The <math.h> functions that operate on the bits of the number, and the
// error helpers of the fdlibm sources in this directory.
//
// One template gives each function for float and for double. The
// long double functions call the double functions, because long double has
// the format of double on the 6502. Most functions use only integer
// operations, which are much faster than the software floating point of
// the 6502.

#include <errno.h>
#include <math.h>
#include <stdint.h>

#include "../float-bits.h"

namespace {

using namespace __float_bits;

/// Return a NaN for a domain error, and set errno to EDOM unless X is
/// already a NaN.
template <typename F> F domain(F x) {
  if (isnan(x))
    return x;
  errno = EDOM;
  return F(__builtin_nan(""));
}

/// Return X, and set errno to ERANGE if X is an infinity.
template <typename F> F check_overflow(F x) {
  if (isinf(x))
    errno = ERANGE;
  return x;
}

/// Return X, and set errno to ERANGE if X is zero.
template <typename F> F check_underflow(F x) {
  if (x == F(0))
    errno = ERANGE;
  return x;
}

// Rounding to an integer.

/// The rounding of round_integer().
enum Rounding { TOWARD_ZERO, DOWN, UP, NEAREST_AWAY, NEAREST_EVEN };

/// Return X rounded to an integer in the direction R.
///
/// The function changes the bits of X. It does no floating-point
/// arithmetic.
template <typename F> F round_integer(F x, Rounding r) {
  using T = Fp<F>;
  using U = typename T::U;
  const U u = T::bits(x);
  const U mag = u & ~T::SIGN;
  const bool neg = u & T::SIGN;
  const int e = T::exp_field(u) - T::BIAS;
  if (e >= T::MANT) // Integer, infinity or NaN.
    return x;
  if (e < 0) { // |x| < 1.
    if (mag == 0)
      return x;
    bool one;
    switch (r) {
    case DOWN:
      one = neg;
      break;
    case UP:
      one = !neg;
      break;
    case NEAREST_AWAY:
      one = e == -1;
      break;
    case NEAREST_EVEN:
      one = e == -1 && (mag & T::MANT_MASK) != 0;
      break;
    default:
      one = false;
    }
    return T::from((u & T::SIGN) | (one ? U(T::BIAS) << T::MANT : 0));
  }
  const U frac_mask = T::MANT_MASK >> e;
  const U frac = u & frac_mask;
  if (frac == 0)
    return x;
  const U unit = frac_mask + 1; // The value 1 in this binade.
  const U half = unit >> 1;
  bool up;
  switch (r) {
  case DOWN:
    up = neg;
    break;
  case UP:
    up = !neg;
    break;
  case NEAREST_AWAY:
    up = frac >= half;
    break;
  case NEAREST_EVEN:
    up = frac > half || (frac == half && (u & unit));
    break;
  default:
    up = false;
  }
  // A carry out of the mantissa increments the exponent, which is correct.
  return T::from((u & ~frac_mask) + (up ? unit : 0));
}

/// Return the part of X after the binary point, and store the integer part
/// of X in *IP. Both have the sign of X.
template <typename F> F split(F x, F *ip) {
  const F i = round_integer(x, TOWARD_ZERO);
  *ip = i;
  if (isinf(x))
    return __builtin_copysign(F(0), x);
  return __builtin_copysign(x - i, x);
}

// Exponents.

/// Return the mantissa of X in [0.5, 1) and store the exponent in *EXP.
template <typename F> F split_exponent(F x, int *exp) {
  using T = Fp<F>;
  using U = typename T::U;
  U u = T::bits(x);
  int f = T::exp_field(u);
  int adjust = 0;
  if (f == T::EMAX || (u & ~T::SIGN) == 0) { // Infinity, NaN or zero.
    *exp = 0;
    return x;
  }
  if (f == 0) { // Subnormal: make it normal.
    x *= T::pow2(T::MANT + 1);
    u = T::bits(x);
    f = T::exp_field(u);
    adjust = T::MANT + 1;
  }
  *exp = f - (T::BIAS - 1) - adjust;
  return T::from((u & ~(U(T::EMAX) << T::MANT)) | (U(T::BIAS - 1) << T::MANT));
}

/// Return X times 2 to the power N, with one rounding.
template <typename F> F scale(F x, long n) {
  using T = Fp<F>;
  if (x == F(0) || !isfinite(x))
    return x;
  // Bring n into the normal range with at most two exact steps in each
  // direction. A step down stops MANT + 1 bits above the subnormal range,
  // so that only the last multiplication rounds.
  constexpr int DOWN_STEP = T::BIAS - 1 - T::MANT - 1;
  F y = x;
  if (n > T::BIAS) {
    y *= T::pow2(T::BIAS);
    n -= T::BIAS;
    if (n > T::BIAS) {
      y *= T::pow2(T::BIAS);
      n -= T::BIAS;
      if (n > T::BIAS)
        n = T::BIAS;
    }
  } else if (n < 1 - T::BIAS) {
    y *= T::pow2(-DOWN_STEP);
    n += DOWN_STEP;
    if (n < 1 - T::BIAS) {
      y *= T::pow2(-DOWN_STEP);
      n += DOWN_STEP;
      if (n < 1 - T::BIAS)
        n = 1 - T::BIAS;
    }
  }
  y *= T::pow2(int(n));
  if (isinf(y))
    return overflow<F>(signbit(x));
  if (y == F(0))
    return underflow<F>(signbit(x));
  return y;
}

/// Return the unbiased exponent of X as an int.
template <typename F> int exponent(F x) {
  using T = Fp<F>;
  using U = typename T::U;
  const U u = T::bits(x) & ~T::SIGN;
  const int f = T::exp_field(u);
  if (f == T::EMAX)
    return u & T::MANT_MASK ? FP_ILOGBNAN : __INT_MAX__;
  if (f != 0)
    return f - T::BIAS;
  if (u == 0) {
    errno = EDOM;
    return FP_ILOGB0;
  }
  // Subnormal: count the leading zeros of the mantissa.
  int e = 1 - T::BIAS;
  for (U m = u; !(m & T::ONE_MANT); m <<= 1)
    --e;
  return e;
}

/// Return the unbiased exponent of X as a floating-point number.
template <typename F> F exponent_fp(F x) {
  if (isnan(x))
    return x;
  if (isinf(x))
    return __builtin_inf();
  if (x == F(0))
    return -pole<F>(0);
  return F(exponent(x));
}

// Neighbors and differences.

/// Return the next number after X in the direction of Y.
template <typename F, typename G> F next_toward(F x, G y) {
  using T = Fp<F>;
  using U = typename T::U;
  if (isnan(x))
    return x;
  if (isnan(y))
    return F(y);
  if (G(x) == y)
    return F(y);
  U u = T::bits(x);
  if ((u & ~T::SIGN) == 0) // The smallest subnormal with the sign of y.
    u = (y < G(0) ? T::SIGN : 0) | 1;
  else if ((G(x) < y) == !(u & T::SIGN))
    ++u; // Away from zero.
  else
    --u; // Toward zero.
  const F r = T::from(u);
  if (isinf(r))
    return overflow<F>(u & T::SIGN);
  if (T::exp_field(u) == 0)
    errno = ERANGE; // Subnormal or zero: underflow.
  return r;
}

/// Return the positive difference of X and Y.
template <typename F> F positive_difference(F x, F y) {
  if (isnan(x))
    return x;
  if (isnan(y))
    return y;
  return x > y ? check_overflow(F(x - y)) : F(0);
}

/// Return the larger of X and Y. A NaN is a missing value.
template <typename F> F larger(F x, F y) {
  if (isnan(y))
    return x;
  if (isnan(x))
    return y;
  if (x == y) // +0 is larger than -0.
    return signbit(x) ? y : x;
  return x > y ? x : y;
}

/// Return the smaller of X and Y. A NaN is a missing value.
template <typename F> F smaller(F x, F y) {
  if (isnan(y))
    return x;
  if (isnan(x))
    return y;
  if (x == y)
    return signbit(x) ? x : y;
  return x < y ? x : y;
}

// Fused multiply-add.

/// A finite number that is not zero, as (-1)^neg * m * 2^e.
struct Unpacked {
  bool neg;
  int e;
  uint64_t m;
};

/// Return X, which is finite and not zero, as an Unpacked.
template <typename F> Unpacked unpack(F x) {
  using T = Fp<F>;
  const auto u = T::bits(x);
  const int f = T::exp_field(u);
  uint64_t m = u & T::MANT_MASK;
  if (f)
    m |= T::ONE_MANT;
  return {bool(u & T::SIGN), (f ? f : 1) - T::BIAS - T::MANT, m};
}

/// Return X * Y + Z with one rounding.
template <typename F> F fused_multiply_add(F x, F y, F z) {
  if (!isfinite(x) || !isfinite(y) || !isfinite(z) || x == F(0) || y == F(0))
    return x * y + z; // Exact product, or a special case.
  if (z == F(0))
    return x * y; // One rounding.

  const Unpacked a = unpack(x), b = unpack(y), c = unpack(z);
  // Put both terms in a 128-bit frame with the top bit at bit 126.
  U128 p = mul64(a.m, b.m);
  int pe = a.e + b.e;
  int n = clz128(p) - 1;
  p = shl128(p, n);
  pe -= n;
  U128 q = {0, c.m};
  int qe = c.e;
  n = clz128(q) - 1;
  q = shl128(q, n);
  qe -= n;
  const bool pneg = a.neg != b.neg;
  int e;
  if (pe >= qe) {
    q = shr128_sticky(q, pe - qe);
    e = pe;
  } else {
    p = shr128_sticky(p, qe - pe);
    e = qe;
  }
  U128 s;
  bool neg = pneg;
  if (pneg == c.neg) {
    s = add128(p, q);
  } else if (less128(p, q)) {
    s = sub128(q, p);
    neg = c.neg;
  } else {
    s = sub128(p, q);
  }
  if ((s.hi | s.lo) == 0)
    return F(0); // An exact zero sum is +0 in round-to-nearest.

  return compose<F>(neg, s, e);
}

/// 2/pi: bit i of the array (from the top of word 0) has the value
/// 2^-(i + 1).
const uint32_t TWO_OVER_PI[8] = {0xa2f9836e, 0x4e441529, 0xfc2757d1,
                                 0xf534ddc0, 0xdb629599, 0x3c439041,
                                 0xfe5163ab, 0xdebbc561};

/// pi/2 * 2^62, rounded.
constexpr uint64_t PIO2_62 = 0x6487ed5110b4611a;

/// Return 96 bits of 2/pi from bit I (I = 1 is the first bit after the
/// binary point).
U128 two_over_pi_bits(int i) {
  const int w = (i - 1) / 32, sh = (i - 1) % 32;
  U128 b = {(uint64_t(TWO_OVER_PI[w]) << 32) | TWO_OVER_PI[w + 1],
            (uint64_t(TWO_OVER_PI[w + 2]) << 32) | TWO_OVER_PI[w + 3]};
  b = shl128(b, sh);
  if (sh)
    b.lo |= TWO_OVER_PI[w + 4] >> (32 - sh);
  return shr128(b, 32);
}

/// Reduce the float X to r = X - n pi/2, with |r| <= pi/4. Store r as
/// y[0] + y[1] and return n (only its two low bits are correct).
///
/// The function multiplies the 24-bit mantissa of X by the bits of 2/pi
/// that change the result modulo 4 (Payne and Hanek), with integers only.
int reduce_pio2(float x, float *y) {
  using T = Fp<float>;
  const uint32_t u = T::bits(x) & ~T::SIGN;
  if (u <= 0x3f490fdb) { // |x| <= pi/4.
    y[0] = x;
    y[1] = 0;
    return 0;
  }
  if (u >= T::INF) { // Infinity or NaN.
    y[0] = y[1] = x - x;
    return 0;
  }
  // |x| = m * 2^e.
  const uint64_t m = (u & T::MANT_MASK) | T::ONE_MANT;
  const int e = T::exp_field(u) - T::BIAS - T::MANT;
  // Bits of 2/pi before bit e - 1 give multiples of 4: skip them.
  const int i0 = e - 1 > 1 ? e - 1 : 1;
  const U128 w = two_over_pi_bits(i0);
  // p = m * w has at most 120 bits. Its value is p * 2^(e - i0 - 95).
  U128 p = mul64(m, w.lo);
  p.hi += m * w.hi;
  // q: |x| * 2/pi modulo 4, with 62 bits after the binary point.
  const uint64_t q = shr128(p, i0 + 33 - e).lo;
  const uint64_t n = (q + (uint64_t(1) << 61)) >> 62;
  int64_t rem = int64_t(q - (n << 62)); // In [-2^61, 2^61].
  const bool rneg = rem < 0;
  // r = rem * 2^-62 * pi/2.
  const uint64_t r = mul64(uint64_t(rneg ? -rem : rem) << 2, PIO2_62).hi;
  const float scale = 0x1p-62f;
  const float y0 = float(r);
  const float y1 = float(int64_t(r - uint64_t(y0)));
  const bool xneg = (T::bits(x) & T::SIGN) != 0;
  const bool neg = xneg != rneg; // x = -(n pi/2 + r) when x < 0.
  y[0] = (neg ? -y0 : y0) * scale;
  y[1] = (neg ? -y1 : y1) * scale;
  return xneg ? -int(n) : int(n);
}

} // namespace

// The C functions are weak, so that a program can define its own version
// of one function and still use the others of this file.
extern "C" {

// The sign of the last lgamma result.
int signgam;

// Error helpers of the fdlibm sources.

/// Return an overflow result for fdlibm.
double __math_oflow(uint32_t sign) { return overflow<double>(sign); }
/// Return an underflow result for fdlibm.
double __math_uflow(uint32_t sign) { return underflow<double>(sign); }
/// Return an underflow result for fdlibm.
double __math_may_uflow(uint32_t sign) { return underflow<double>(sign); }
/// Return a pole error result for fdlibm.
double __math_divzero(uint32_t sign) { return pole<double>(sign); }
/// Return a domain error result for fdlibm.
double __math_invalid(double x) { return domain(x); }
/// Check a result for overflow for fdlibm.
double __math_check_oflow(double x) { return check_overflow(x); }
/// Check a result for underflow for fdlibm.
double __math_check_uflow(double x) { return check_underflow(x); }
/// Return an overflow result for fdlibm (float).
float __math_oflowf(uint32_t sign) { return overflow<float>(sign); }
/// Return an underflow result for fdlibm (float).
float __math_uflowf(uint32_t sign) { return underflow<float>(sign); }
/// Return an underflow result for fdlibm (float).
float __math_may_uflowf(uint32_t sign) { return underflow<float>(sign); }
/// Return a pole error result for fdlibm (float).
float __math_divzerof(uint32_t sign) { return pole<float>(sign); }
/// Return a domain error result for fdlibm (float).
float __math_invalidf(float x) { return domain(x); }
/// Check a result for overflow for fdlibm (float).
float __math_check_oflowf(float x) { return check_overflow(x); }
/// Check a result for underflow for fdlibm (float).
float __math_check_uflowf(float x) { return check_underflow(x); }

/// Reduce X for the float trigonometric kernels of fdlibm.
int __rem_pio2f(float x, float *y) { return reduce_pio2(x, y); }

/// Return the logarithm of |gamma(X)|, and store its sign in signgam.
__attribute__((weak)) double lgamma(double x) { return lgamma_r(x, &signgam); }

/// Return lgamma(X). gamma is the old name of lgamma.
__attribute__((weak)) double gamma(double x) { return lgamma_r(x, &signgam); }

/// Return lgamma(X) (long double).
__attribute__((weak)) long double lgammal(long double x) {
  return lgamma_r(x, &signgam);
}

/// Store sin(X) in *SINP and cos(X) in *COSP.
__attribute__((weak)) void sincos(double x, double *sinp, double *cosp) {
  *sinp = sin(x);
  *cosp = cos(x);
}

/// Store sin(X) in *SINP and cos(X) in *COSP (float).
__attribute__((weak)) void sincosf(float x, float *sinp, float *cosp) {
  *sinp = sinf(x);
  *cosp = cosf(x);
}

/// Store sin(X) in *SINP and cos(X) in *COSP (long double).
__attribute__((weak)) void sincosl(long double x, long double *sinp,
                                   long double *cosp) {
  *sinp = sin(x);
  *cosp = cos(x);
}

// double

/// Return the absolute value of X.
__attribute__((weak)) double fabs(double x) { return __builtin_fabs(x); }
/// Return X with the sign of Y.
__attribute__((weak)) double copysign(double x, double y) {
  return __builtin_copysign(x, y);
}
/// Return a quiet NaN (TAGP is not used).
__attribute__((weak)) double nan(const char *tagp) { return __builtin_nan(""); }
/// Return X rounded up to an integer.
__attribute__((weak)) double ceil(double x) { return round_integer(x, UP); }
/// Return X rounded down to an integer.
__attribute__((weak)) double floor(double x) { return round_integer(x, DOWN); }
/// Return X rounded toward zero to an integer.
__attribute__((weak)) double trunc(double x) {
  return round_integer(x, TOWARD_ZERO);
}
/// Return X rounded to the nearest integer, halfway cases away from zero.
__attribute__((weak)) double round(double x) {
  return round_integer(x, NEAREST_AWAY);
}
/// Return X rounded to the nearest integer, halfway cases to even.
__attribute__((weak)) double rint(double x) {
  return round_integer(x, NEAREST_EVEN);
}
/// Return X rounded to the nearest integer, halfway cases to even.
__attribute__((weak)) double nearbyint(double x) {
  return round_integer(x, NEAREST_EVEN);
}
/// Return X rounded to the nearest long, halfway cases to even.
__attribute__((weak)) long lrint(double x) { return long(rint(x)); }
/// Return X rounded to the nearest long long, halfway cases to even.
__attribute__((weak)) long long llrint(double x) { return (long long)rint(x); }
/// Return X rounded to the nearest long, halfway cases away from zero.
__attribute__((weak)) long lround(double x) { return long(round(x)); }
/// Return X rounded to the nearest long long, halfway cases away from zero.
__attribute__((weak)) long long llround(double x) {
  return (long long)round(x);
}
/// Return the fraction of X and store its integer part in *IPTR.
__attribute__((weak)) double modf(double x, double *iptr) {
  return split(x, iptr);
}
/// Return the mantissa of X in [0.5, 1) and store the exponent in *EXP.
__attribute__((weak)) double frexp(double x, int *exp) {
  return split_exponent(x, exp);
}
/// Return X times 2 to the power EXP.
__attribute__((weak)) double ldexp(double x, int exp) { return scale(x, exp); }
/// Return X times 2 to the power N.
__attribute__((weak)) double scalbn(double x, int n) { return scale(x, n); }
/// Return X times 2 to the power N.
__attribute__((weak)) double scalbln(double x, long n) { return scale(x, n); }
/// Return the unbiased exponent of X as an int.
__attribute__((weak)) int ilogb(double x) { return exponent(x); }
/// Return the unbiased exponent of X.
__attribute__((weak)) double logb(double x) { return exponent_fp(x); }
/// Return the next number after X in the direction of Y.
__attribute__((weak)) double nextafter(double x, double y) {
  return next_toward(x, y);
}
/// Return the next number after X in the direction of Y.
__attribute__((weak)) double nexttoward(double x, long double y) {
  return next_toward(x, y);
}
/// Return the positive difference of X and Y.
__attribute__((weak)) double fdim(double x, double y) {
  return positive_difference(x, y);
}
/// Return the larger of X and Y.
__attribute__((weak)) double fmax(double x, double y) { return larger(x, y); }
/// Return the smaller of X and Y.
__attribute__((weak)) double fmin(double x, double y) { return smaller(x, y); }
/// Return X * Y + Z with one rounding.
__attribute__((weak)) double fma(double x, double y, double z) {
  return fused_multiply_add(x, y, z);
}

// float

/// Return the absolute value of X (float).
__attribute__((weak)) float fabsf(float x) { return __builtin_fabsf(x); }
/// Return X with the sign of Y (float).
__attribute__((weak)) float copysignf(float x, float y) {
  return __builtin_copysignf(x, y);
}
/// Return a quiet NaN (TAGP is not used) (float).
__attribute__((weak)) float nanf(const char *tagp) {
  return __builtin_nanf("");
}
/// Return X rounded up to an integer (float).
__attribute__((weak)) float ceilf(float x) { return round_integer(x, UP); }
/// Return X rounded down to an integer (float).
__attribute__((weak)) float floorf(float x) { return round_integer(x, DOWN); }
/// Return X rounded toward zero to an integer (float).
__attribute__((weak)) float truncf(float x) {
  return round_integer(x, TOWARD_ZERO);
}
/// Return X rounded to the nearest integer, halfway cases away from zero
/// (float).
__attribute__((weak)) float roundf(float x) {
  return round_integer(x, NEAREST_AWAY);
}
/// Return X rounded to the nearest integer, halfway cases to even (float).
__attribute__((weak)) float rintf(float x) {
  return round_integer(x, NEAREST_EVEN);
}
/// Return X rounded to the nearest integer, halfway cases to even (float).
__attribute__((weak)) float nearbyintf(float x) {
  return round_integer(x, NEAREST_EVEN);
}
/// Return X rounded to the nearest long, halfway cases to even (float).
__attribute__((weak)) long lrintf(float x) { return long(rintf(x)); }
/// Return X rounded to the nearest long long, halfway cases to even (float).
__attribute__((weak)) long long llrintf(float x) { return (long long)rintf(x); }
/// Return X rounded to the nearest long, halfway cases away from zero (float).
__attribute__((weak)) long lroundf(float x) { return long(roundf(x)); }
/// Return X rounded to the nearest long long, halfway cases away from zero
/// (float).
__attribute__((weak)) long long llroundf(float x) {
  return (long long)roundf(x);
}
/// Return the fraction of X and store its integer part in *IPTR (float).
__attribute__((weak)) float modff(float x, float *iptr) {
  return split(x, iptr);
}
/// Return the mantissa of X in [0.5, 1) and store the exponent in *EXP (float).
__attribute__((weak)) float frexpf(float x, int *exp) {
  return split_exponent(x, exp);
}
/// Return X times 2 to the power EXP (float).
__attribute__((weak)) float ldexpf(float x, int exp) { return scale(x, exp); }
/// Return X times 2 to the power N (float).
__attribute__((weak)) float scalbnf(float x, int n) { return scale(x, n); }
/// Return X times 2 to the power N (float).
__attribute__((weak)) float scalblnf(float x, long n) { return scale(x, n); }
/// Return the unbiased exponent of X as an int (float).
__attribute__((weak)) int ilogbf(float x) { return exponent(x); }
/// Return the unbiased exponent of X (float).
__attribute__((weak)) float logbf(float x) { return exponent_fp(x); }
/// Return the next number after X in the direction of Y (float).
__attribute__((weak)) float nextafterf(float x, float y) {
  return next_toward(x, y);
}
/// Return the next number after X in the direction of Y (float).
__attribute__((weak)) float nexttowardf(float x, long double y) {
  return next_toward(x, y);
}
/// Return the positive difference of X and Y (float).
__attribute__((weak)) float fdimf(float x, float y) {
  return positive_difference(x, y);
}
/// Return the larger of X and Y (float).
__attribute__((weak)) float fmaxf(float x, float y) { return larger(x, y); }
/// Return the smaller of X and Y (float).
__attribute__((weak)) float fminf(float x, float y) { return smaller(x, y); }
/// Return X * Y + Z with one rounding (float).
__attribute__((weak)) float fmaf(float x, float y, float z) {
  return fused_multiply_add(x, y, z);
}

// long double: the format of double.

/// Return the absolute value of X (long double).
__attribute__((weak)) long double fabsl(long double x) { return fabs(x); }
/// Return X with the sign of Y (long double).
__attribute__((weak)) long double copysignl(long double x, long double y) {
  return copysign(x, y);
}
/// Return a quiet NaN (TAGP is not used) (long double).
__attribute__((weak)) long double nanl(const char *tagp) { return nan(tagp); }
/// Return X rounded up to an integer (long double).
__attribute__((weak)) long double ceill(long double x) { return ceil(x); }
/// Return X rounded down to an integer (long double).
__attribute__((weak)) long double floorl(long double x) { return floor(x); }
/// Return X rounded toward zero to an integer (long double).
__attribute__((weak)) long double truncl(long double x) { return trunc(x); }
/// Return X rounded to the nearest integer, halfway cases away from zero (long
/// double).
__attribute__((weak)) long double roundl(long double x) { return round(x); }
/// Return X rounded to the nearest integer, halfway cases to even (long
/// double).
__attribute__((weak)) long double rintl(long double x) { return rint(x); }
/// Return X rounded to the nearest integer, halfway cases to even (long
/// double).
__attribute__((weak)) long double nearbyintl(long double x) {
  return nearbyint(x);
}
/// Return X rounded to the nearest long, halfway cases to even (long double).
__attribute__((weak)) long lrintl(long double x) { return lrint(x); }
/// Return X rounded to the nearest long long, halfway cases to even (long
/// double).
__attribute__((weak)) long long llrintl(long double x) { return llrint(x); }
/// Return X rounded to the nearest long, halfway cases away from zero (long
/// double).
__attribute__((weak)) long lroundl(long double x) { return lround(x); }
/// Return X rounded to the nearest long long, halfway cases away from zero
/// (long double).
__attribute__((weak)) long long llroundl(long double x) { return llround(x); }
/// Return the fraction of X and store its integer part in *IPTR (long double).
__attribute__((weak)) long double modfl(long double x, long double *iptr) {
  double i;
  const double f = modf(x, &i);
  *iptr = i;
  return f;
}
/// Return the mantissa of X in [0.5, 1) and store the exponent in *EXP (long
/// double).
__attribute__((weak)) long double frexpl(long double x, int *exp) {
  return frexp(x, exp);
}
/// Return X times 2 to the power EXP (long double).
__attribute__((weak)) long double ldexpl(long double x, int exp) {
  return ldexp(x, exp);
}
/// Return X times 2 to the power N (long double).
__attribute__((weak)) long double scalbnl(long double x, int n) {
  return scalbn(x, n);
}
/// Return X times 2 to the power N (long double).
__attribute__((weak)) long double scalblnl(long double x, long n) {
  return scalbln(x, n);
}
/// Return the unbiased exponent of X as an int (long double).
__attribute__((weak)) int ilogbl(long double x) { return ilogb(x); }
/// Return the unbiased exponent of X (long double).
__attribute__((weak)) long double logbl(long double x) { return logb(x); }
/// Return the next number after X in the direction of Y (long double).
__attribute__((weak)) long double nextafterl(long double x, long double y) {
  return nextafter(x, y);
}
/// Return the next number after X in the direction of Y (long double).
__attribute__((weak)) long double nexttowardl(long double x, long double y) {
  return nextafter(x, y);
}
/// Return the positive difference of X and Y (long double).
__attribute__((weak)) long double fdiml(long double x, long double y) {
  return fdim(x, y);
}
/// Return the larger of X and Y (long double).
__attribute__((weak)) long double fmaxl(long double x, long double y) {
  return fmax(x, y);
}
/// Return the smaller of X and Y (long double).
__attribute__((weak)) long double fminl(long double x, long double y) {
  return fmin(x, y);
}
/// Return X * Y + Z with one rounding (long double).
__attribute__((weak)) long double fmal(long double x, long double y,
                                       long double z) {
  return fma(x, y, z);
}

} // extern "C"
