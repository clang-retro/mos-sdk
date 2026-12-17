// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Internal C++ header: the bits of float and double, 128-bit integers and
// the rounding of a wide result to float or double. math/math.cc and
// strtod.cc use it.

#ifndef _MOS_FLOAT_BITS_H_
#define _MOS_FLOAT_BITS_H_

#include <errno.h>
#include <stdint.h>

namespace __float_bits {

/// The IEEE 754 format of the floating-point type F.
template <typename F> struct Format;

/// binary32.
template <> struct Format<float> {
  using U = uint32_t;
  static constexpr int MANT = 23;
};

/// binary64.
template <> struct Format<double> {
  using U = uint64_t;
  static constexpr int MANT = 52;
};

/// Constants and bit access for the floating-point type F.
template <typename F> struct Fp : Format<F> {
  using typename Format<F>::U;
  using Format<F>::MANT;
  static constexpr int BITS = 8 * sizeof(F);
  static constexpr int EMAX = (1 << (BITS - 1 - MANT)) - 1; // All ones.
  static constexpr int BIAS = EMAX >> 1;
  static constexpr U SIGN = U(1) << (BITS - 1);
  static constexpr U ONE_MANT = U(1) << MANT; // The hidden bit.
  static constexpr U MANT_MASK = ONE_MANT - 1;
  static constexpr U INF = U(EMAX) << MANT;

  /// Return the bits of X.
  static U bits(F x) {
    U u;
    __builtin_memcpy(&u, &x, sizeof u);
    return u;
  }

  /// Return the number that has the bits U.
  static F from(U u) {
    F x;
    __builtin_memcpy(&x, &u, sizeof x);
    return x;
  }

  /// Return the biased exponent field of the bits U.
  static int exp_field(U u) { return int((u >> MANT) & EMAX); }

  /// Return 2 to the power N for N in the normal range.
  static F pow2(int n) { return from(U(n + BIAS) << MANT); }
};

// Error helpers. They set errno as C requires for MATH_ERRNO.

/// Return +-infinity for an overflow, and set errno to ERANGE.
template <typename F> F overflow(uint32_t sign) {
  errno = ERANGE;
  return sign ? -__builtin_inf() : __builtin_inf();
}

/// Return +-0 for an underflow, and set errno to ERANGE.
template <typename F> F underflow(uint32_t sign) {
  errno = ERANGE;
  return sign ? F(-0.0) : F(0.0);
}

/// Return +-infinity for a pole error, and set errno to ERANGE.
template <typename F> F pole(uint32_t sign) { return overflow<F>(sign); }

/// A 128-bit unsigned integer.
struct U128 {
  uint64_t hi, lo;
};

/// Return the 128-bit product of A and B.
inline U128 mul64(uint64_t a, uint64_t b) {
  const uint64_t al = uint32_t(a), ah = a >> 32;
  const uint64_t bl = uint32_t(b), bh = b >> 32;
  const uint64_t ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
  const uint64_t mid = (ll >> 32) + uint32_t(lh) + uint32_t(hl);
  return {hh + (lh >> 32) + (hl >> 32) + (mid >> 32),
          (mid << 32) | uint32_t(ll)};
}

/// Return the number of leading zero bits of V, or 128 if V is zero.
inline int clz128(U128 v) {
  if (v.hi)
    return __builtin_clzll(v.hi);
  return v.lo ? 64 + __builtin_clzll(v.lo) : 128;
}

/// Return V shifted left by N bits, for N in [0, 127].
inline U128 shl128(U128 v, int n) {
  if (n == 0)
    return v;
  if (n >= 64)
    return {v.lo << (n - 64), 0};
  return {(v.hi << n) | (v.lo >> (64 - n)), v.lo << n};
}

/// Return V shifted right by N bits, for N >= 0.
inline U128 shr128(U128 v, int n) {
  if (n == 0)
    return v;
  if (n >= 128)
    return {0, 0};
  if (n >= 64)
    return {0, v.hi >> (n - 64)};
  return {v.hi >> n, (v.lo >> n) | (v.hi << (64 - n))};
}

/// Return bit I of V, for I >= 0.
inline bool bit128(U128 v, int i) {
  if (i >= 128)
    return false;
  return i >= 64 ? (v.hi >> (i - 64)) & 1 : (v.lo >> i) & 1;
}

/// Return true if one of the bits below bit I of V is set.
inline bool any_below128(U128 v, int i) {
  if (i <= 0)
    return false;
  if (i >= 128)
    return (v.hi | v.lo) != 0;
  const U128 low = shl128(v, 128 - i);
  return (low.hi | low.lo) != 0;
}

/// Return V shifted right by N bits. Bit 0 of the result is set when a
/// bit that is not zero goes out (the "sticky" bit).
inline U128 shr128_sticky(U128 v, int n) {
  if (n <= 0)
    return v;
  if (n >= 128)
    return {0, (v.hi | v.lo) != 0};
  U128 r;
  uint64_t lost;
  if (n >= 64) {
    lost = n == 64 ? v.lo : (v.lo | (v.hi << (128 - n)));
    r = {0, v.hi >> (n - 64)};
  } else {
    lost = v.lo << (64 - n);
    r = {v.hi >> n, (v.lo >> n) | (v.hi << (64 - n))};
  }
  r.lo |= lost != 0;
  return r;
}

/// Return true if A is less than B.
inline bool less128(U128 a, U128 b) {
  return a.hi < b.hi || (a.hi == b.hi && a.lo < b.lo);
}

/// Return A + B.
inline U128 add128(U128 a, U128 b) {
  const uint64_t lo = a.lo + b.lo;
  return {a.hi + b.hi + (lo < a.lo), lo};
}

/// Return A - B, for A >= B.
inline U128 sub128(U128 a, U128 b) {
  return {a.hi - b.hi - (a.lo < b.lo), a.lo - b.lo};
}

/// Return (-1)^NEG * S * 2^E rounded to F, to nearest with ties to even.
/// Bit 0 of S must be set when S is not exact (the "sticky" bit). S must
/// not be zero. Set errno to ERANGE if the result overflows, or if it is
/// below the normal range and not exact.
template <typename F> F compose(bool neg, U128 s, int e) {
  using T = Fp<F>;
  using U = typename T::U;
  const int k = 127 - clz128(s); // The position of the top bit.
  int biased = e + k + T::BIAS;
  int r; // The number of bits to remove.
  const bool tiny = biased < 1;
  if (!tiny) {
    r = k - T::MANT;
  } else { // Subnormal: the last bit has the value 2^(1 - BIAS - MANT).
    r = 1 - T::BIAS - T::MANT - e;
    biased = 1;
  }
  if (biased >= T::EMAX)
    return overflow<F>(neg);
  uint64_t m;
  if (r <= 0) {
    m = shl128(s, -r).lo;
  } else {
    // Round to nearest, ties to even.
    const U128 kept = shr128(s, r);
    const bool round_bit = bit128(s, r - 1);
    m = kept.lo;
    const bool sticky = any_below128(s, r - 1);
    if (round_bit && (sticky || (m & 1)))
      ++m;
    if (tiny && (round_bit || sticky))
      errno = ERANGE; // IEEE 754 underflow: tiny and not exact.
  }
  // The hidden bit of m adds 1 to the exponent field: biased - 1 is
  // correct for normal and for subnormal numbers, and a carry out of the
  // mantissa is correct too.
  const U bits = (U(biased - 1) << T::MANT) + U(m);
  if (bits >= T::INF)
    return overflow<F>(neg);
  return T::from(bits | (neg ? T::SIGN : 0));
}

} // namespace __float_bits

#endif // not _MOS_FLOAT_BITS_H_
