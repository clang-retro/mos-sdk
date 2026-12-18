// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// strtod, strtof, strtold and atof (ISO C11 7.22.1.1, 7.22.1.3), and
// wcstod, wcstof and wcstold (7.29.4.1.1). One template reads both narrow
// and wide strings.
//
// The functions accept decimal and hexadecimal numbers, INF, INFINITY and
// NAN. They round to nearest. When the decimal number is exact in the
// type with a few digits, the result comes from one floating-point
// operation. Otherwise the functions multiply the first 19 digits by a
// power of ten with 128 bits of precision. The result is then correctly
// rounded, except when the number is less than about 2^-100 (relative)
// from a value halfway between two numbers of the type.

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <wchar.h>

#include "float-bits.h"
#include "util.h"

using namespace __float_bits;

namespace {

using __impl::to_ascii;

/// Return true if S starts with the lowercase word W, in any case.
template <typename C> bool starts_with(const C *s, const char *w) {
  for (; *w; ++s, ++w)
    if (tolower(to_ascii(*s)) != *w)
      return false;
  return true;
}

/// Return the value of the hexadecimal digit C, or -1.
template <typename C> int hex_digit(C wc) {
  char c = char(to_ascii(wc));
  if (c >= '0' && c <= '9')
    return c - '0';
  c = char(tolower((unsigned char)c));
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  return -1;
}

/// A positive number m * 2^e with a 128-bit mantissa that has its top bit
/// set.
struct Wide {
  U128 m;
  int e;
};

/// Return A * B, truncated to 128 bits. Bit 0 is set when bits go out.
Wide multiply(Wide a, Wide b) {
  const U128 ll = mul64(a.m.lo, b.m.lo), lh = mul64(a.m.lo, b.m.hi);
  const U128 hl = mul64(a.m.hi, b.m.lo), hh = mul64(a.m.hi, b.m.hi);
  // Add the four partial products into 256 bits: w3 w2 w1 w0.
  uint64_t w1 = ll.hi, w2 = 0, w3 = 0, c;
  w1 += lh.lo;
  c = w1 < lh.lo;
  w1 += hl.lo;
  c += w1 < hl.lo;
  w2 = lh.hi + c;
  c = w2 < c;
  w2 += hl.hi;
  c += w2 < hl.hi;
  w2 += hh.lo;
  c += w2 < hh.lo;
  w3 = hh.hi + c;
  U128 r = {w3, w2};
  int e = a.e + b.e + 128;
  bool lost = w1 || ll.lo;
  if (!(r.hi >> 63)) { // Normalize: the top bit is at bit 254 or 255.
    lost = lost || (w1 << 1);
    r = {(r.hi << 1) | (r.lo >> 63), (r.lo << 1) | (w1 >> 63)};
    --e;
  }
  r.lo |= lost;
  return {r, e};
}

/// Return 10 to the power N (N >= 0), or 10 to the power -N when RECIP is
/// true. The result is exact while it fits in 128 bits.
Wide power_of_ten(unsigned n, bool recip) {
  // 10 and 0.1 with 128 bits. 0.1 is rounded up, so that the sticky bit
  // also marks it as inexact.
  Wide base = recip ? Wide{{0xcccccccccccccccc, 0xcccccccccccccccd}, -131}
                    : Wide{{0xa000000000000000, 0}, -124};
  Wide r = {{1ULL << 63, 0}, -127}; // 1.
  for (; n; n >>= 1) {
    if (n & 1)
      r = multiply(r, base);
    if (n > 1)
      base = multiply(base, base);
  }
  return r;
}

/// Return the number in NPTR as F, and set *ENDPTR to the first character
/// after the number. C is char or wchar_t.
template <typename F, typename C> F string_to(const C *nptr, C **endptr) {
  using T = Fp<F>;
  const C *s = nptr;
  while (isspace(to_ascii(*s)))
    ++s;
  bool neg = false;
  if (*s == '+' || *s == '-')
    neg = *s++ == '-';
  const F sign = neg ? F(-1) : F(1);

  // Infinity and NaN.
  if (starts_with(s, "inf")) {
    s += starts_with(s, "infinity") ? 8 : 3;
    if (endptr)
      *endptr = (C *)s;
    return sign * F(__builtin_inf());
  }
  if (starts_with(s, "nan")) {
    s += 3;
    if (*s == '(') { // NAN(n-char-sequence)
      const C *p = s + 1;
      while (isalnum(to_ascii(*p)) || *p == '_')
        ++p;
      if (*p == ')')
        s = p + 1;
    }
    if (endptr)
      *endptr = (C *)s;
    return __builtin_copysign(F(__builtin_nan("")), sign);
  }

  const bool hex =
      s[0] == '0' && (s[1] == 'x' || s[1] == 'X') &&
      (hex_digit(s[2]) >= 0 || (s[2] == '.' && hex_digit(s[3]) >= 0));
  if (hex)
    s += 2;
  const unsigned radix = hex ? 16 : 10;
  const unsigned max_digits = hex ? 16 : 19; // The digits that fit in m.

  // The mantissa: the first significant digits in m, the others in sticky.
  uint64_t m = 0;
  unsigned digits = 0;
  bool sticky = false, any = false, point = false;
  long exp = 0; // In digits: radix^exp.
  for (;; ++s) {
    if (*s == '.' && !point) {
      point = true;
      continue;
    }
    const int d =
        hex ? hex_digit(*s) : (*s >= '0' && *s <= '9' ? *s - '0' : -1);
    if (d < 0)
      break;
    any = true;
    if (digits < max_digits) {
      if (m || d) {
        m = m * radix + unsigned(d);
        ++digits;
      }
      if (point)
        --exp;
    } else {
      sticky |= d != 0;
      if (!point)
        ++exp;
    }
  }
  if (!any) { // No conversion.
    if (endptr)
      *endptr = (C *)nptr;
    return F(0);
  }

  // The exponent part, only when digits follow.
  bool hex_scaled = false; // exp is binary.
  if ((hex && (*s == 'p' || *s == 'P')) || (!hex && (*s == 'e' || *s == 'E'))) {
    const C *p = s + 1;
    bool eneg = false;
    if (*p == '+' || *p == '-')
      eneg = *p++ == '-';
    if (*p >= '0' && *p <= '9') {
      long n = 0;
      for (; *p >= '0' && *p <= '9'; ++p)
        if (n < 100000)
          n = n * 10 + (*p - '0');
      // The exponent of a hexadecimal number is binary: 16^exp = 2^(4 exp).
      if (hex)
        exp = 4 * exp + (eneg ? -n : n);
      else
        exp += eneg ? -n : n;
      hex_scaled = hex;
      s = p;
    }
  }
  if (endptr)
    *endptr = (C *)s;
  if (m == 0)
    return sign * F(0);
  if (exp > 100000)
    exp = 100000;
  if (exp < -100000)
    exp = -100000;

  // Put m at the top of 128 bits.
  const int z = __builtin_clzll(m);
  Wide v = {{m << z, sticky}, -64 - z};
  if (hex) {
    // Keep the binary exponent in the range of int (16 bits).
    const long be = hex_scaled ? exp : 4 * exp;
    if (be > 5000)
      return overflow<F>(neg);
    if (be < -5000)
      return underflow<F>(neg);
    return compose<F>(neg, v.m, v.e + int(be));
  }

  // Exact cases: m and 10^|exp| are exact in F and one operation rounds.
  constexpr int EXACT_DIGITS = T::MANT == 52 ? 22 : 10;
  if (!sticky && (m >> (T::MANT + 1)) == 0 && exp >= -EXACT_DIGITS &&
      exp <= EXACT_DIGITS) {
    F p = 1;
    for (long i = exp < 0 ? -exp : exp; i; --i)
      p *= 10; // Exact.
    return sign * (exp < 0 ? F(m) / p : F(m) * p);
  }

  // A decimal exponent out of every range gives infinity or zero.
  if (exp > 400)
    return overflow<F>(neg);
  if (exp < -400 - 20)
    return underflow<F>(neg);
  if (exp)
    v = multiply(v, power_of_ten(exp < 0 ? -exp : exp, exp < 0));
  return compose<F>(neg, v.m, v.e);
}

} // namespace

extern "C" {

/// Return the number at the start of NPTR as a double.
__attribute__((weak)) double strtod(const char *__restrict__ nptr,
                                    char **__restrict__ endptr) {
  return string_to<double>(nptr, endptr);
}

/// Return the number at the start of NPTR as a float.
__attribute__((weak)) float strtof(const char *__restrict__ nptr,
                                   char **__restrict__ endptr) {
  return string_to<float>(nptr, endptr);
}

/// Return the number at the start of NPTR as a long double.
__attribute__((weak)) long double strtold(const char *__restrict__ nptr,
                                          char **__restrict__ endptr) {
  return string_to<double>(nptr, endptr);
}

/// Return the number at the start of NPTR as a double.
__attribute__((weak)) double atof(const char *nptr) {
  return string_to<double>(nptr, (char **)nullptr);
}

/// Return the number at the start of the wide string NPTR as a double.
__attribute__((weak)) double wcstod(const wchar_t *__restrict__ nptr,
                                    wchar_t **__restrict__ endptr) {
  return string_to<double>(nptr, endptr);
}

/// Return the number at the start of the wide string NPTR as a float.
__attribute__((weak)) float wcstof(const wchar_t *__restrict__ nptr,
                                   wchar_t **__restrict__ endptr) {
  return string_to<float>(nptr, endptr);
}

/// Return the number at the start of the wide string NPTR as a long double.
__attribute__((weak)) long double wcstold(const wchar_t *__restrict__ nptr,
                                          wchar_t **__restrict__ endptr) {
  return string_to<double>(nptr, endptr);
}

} // extern "C"
