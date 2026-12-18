// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Wide string functions (ISO C11 7.29.4), multibyte conversion functions
// (7.22.7, 7.22.8, 7.28.1, 7.29.6) and wcsftime (7.29.5) for the "C"
// locale.
//
// The multibyte encoding of the "C" locale uses one byte for each
// character: the byte B is the wide character B. A wide character above 255
// has no multibyte form, and a conversion of it to bytes fails with EILSEQ.
// The encoding has no shift states, so a conversion state holds no data.

#include <wchar.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <uchar.h>

// The largest wide character that has a multibyte form.
#define MB_MAX_WC 0xFFul

// Wide string copying (7.29.4.2).

/// Copy the wide string S2, with its null character, to S1. Return S1.
__attribute__((weak)) wchar_t *wcscpy(wchar_t *__restrict__ s1,
                                      const wchar_t *__restrict__ s2) {
  wchar_t *d = s1;
  while ((*d++ = *s2++))
    ;
  return s1;
}

/// Copy not more than N wide characters of S2 to S1. If S2 is shorter than
/// N, fill the remainder of S1 with null characters. Return S1.
__attribute__((weak)) wchar_t *
wcsncpy(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2, size_t n) {
  wchar_t *d = s1;
  for (; n && *s2; --n)
    *d++ = *s2++;
  for (; n; --n)
    *d++ = 0;
  return s1;
}

/// Copy N wide characters from S2 to S1. The objects must not overlap.
/// Return S1.
__attribute__((weak)) wchar_t *
wmemcpy(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2, size_t n) {
  return (wchar_t *)memcpy(s1, s2, n * sizeof(wchar_t));
}

/// Copy N wide characters from S2 to S1. The objects can overlap. Return S1.
__attribute__((weak)) wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2,
                                        size_t n) {
  return (wchar_t *)memmove(s1, s2, n * sizeof(wchar_t));
}

// Wide string concatenation (7.29.4.3).

/// Append the wide string S2 to the end of S1. Return S1.
__attribute__((weak)) wchar_t *wcscat(wchar_t *__restrict__ s1,
                                      const wchar_t *__restrict__ s2) {
  wcscpy(s1 + wcslen(s1), s2);
  return s1;
}

/// Append not more than N wide characters of S2, and then a null character,
/// to the end of S1. Return S1.
__attribute__((weak)) wchar_t *
wcsncat(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2, size_t n) {
  wchar_t *d = s1 + wcslen(s1);
  for (; n && *s2; --n)
    *d++ = *s2++;
  *d = 0;
  return s1;
}

// Wide string comparison (7.29.4.4).

/// Compare the wide strings S1 and S2. Return a value less than, equal to or
/// more than zero when S1 is less than, equal to or more than S2.
__attribute__((weak)) int wcscmp(const wchar_t *s1, const wchar_t *s2) {
  for (; *s1 == *s2; ++s1, ++s2)
    if (!*s1)
      return 0;
  return *s1 < *s2 ? -1 : 1;
}

/// Compare the wide strings S1 and S2 in the collation order of the locale.
/// The "C" locale uses the order of wcscmp.
__attribute__((weak)) int wcscoll(const wchar_t *s1, const wchar_t *s2) {
  return wcscmp(s1, s2);
}

/// Compare not more than N wide characters of S1 and S2. Refer to wcscmp.
__attribute__((weak)) int wcsncmp(const wchar_t *s1, const wchar_t *s2,
                                  size_t n) {
  for (; n; --n, ++s1, ++s2) {
    if (*s1 != *s2)
      return *s1 < *s2 ? -1 : 1;
    if (!*s1)
      return 0;
  }
  return 0;
}

/// Transform the wide string S2 so that wcscmp of two results gives the
/// order of wcscoll. In the "C" locale, the result is a copy of S2. Write
/// not more than N wide characters to S1, and return the length of the
/// result.
__attribute__((weak)) size_t wcsxfrm(wchar_t *__restrict__ s1,
                                     const wchar_t *__restrict__ s2, size_t n) {
  size_t len = wcslen(s2);
  if (len < n)
    wcscpy(s1, s2);
  return len;
}

/// Compare the first N wide characters of S1 and S2. Refer to wcscmp.
__attribute__((weak)) int wmemcmp(const wchar_t *s1, const wchar_t *s2,
                                  size_t n) {
  for (; n; --n, ++s1, ++s2)
    if (*s1 != *s2)
      return *s1 < *s2 ? -1 : 1;
  return 0;
}

// Wide string search (7.29.4.5).

/// Return a pointer to the first C in the wide string S, or a null pointer.
/// The null character at the end of S is part of the search.
__attribute__((weak)) wchar_t *wcschr(const wchar_t *s, wchar_t c) {
  for (;; ++s) {
    if (*s == c)
      return (wchar_t *)s;
    if (!*s)
      return NULL;
  }
}

/// Return true if the wide string SET contains C (not the null character).
static int in_set(wchar_t c, const wchar_t *set) {
  for (; *set; ++set)
    if (*set == c)
      return 1;
  return 0;
}

/// Return the length of the first part of S1 that has no character of S2.
__attribute__((weak)) size_t wcscspn(const wchar_t *s1, const wchar_t *s2) {
  const wchar_t *p = s1;
  while (*p && !in_set(*p, s2))
    ++p;
  return p - s1;
}

/// Return a pointer to the first character of S1 that is in S2, or a null
/// pointer.
__attribute__((weak)) wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2) {
  s1 += wcscspn(s1, s2);
  return *s1 ? (wchar_t *)s1 : NULL;
}

/// Return a pointer to the last C in the wide string S, or a null pointer.
/// The null character at the end of S is part of the search.
__attribute__((weak)) wchar_t *wcsrchr(const wchar_t *s, wchar_t c) {
  const wchar_t *found = NULL;
  for (;; ++s) {
    if (*s == c)
      found = s;
    if (!*s)
      return (wchar_t *)found;
  }
}

/// Return the length of the first part of S1 that has only characters of S2.
__attribute__((weak)) size_t wcsspn(const wchar_t *s1, const wchar_t *s2) {
  const wchar_t *p = s1;
  while (*p && in_set(*p, s2))
    ++p;
  return p - s1;
}

/// Return a pointer to the first copy of the wide string S2 in S1, or a null
/// pointer. If S2 is empty, return S1.
__attribute__((weak)) wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2) {
  size_t n = wcslen(s2);
  if (!n)
    return (wchar_t *)s1;
  for (; (s1 = wcschr(s1, *s2)); ++s1)
    if (!wmemcmp(s1, s2, n))
      return (wchar_t *)s1;
  return NULL;
}

/// Find the next token in S1, or in the string that *PTR holds when S1 is a
/// null pointer. Characters of S2 separate the tokens. Return the token, or a
/// null pointer if there are no more tokens.
__attribute__((weak)) wchar_t *wcstok(wchar_t *__restrict__ s1,
                                      const wchar_t *__restrict__ s2,
                                      wchar_t **__restrict__ ptr) {
  if (!s1)
    s1 = *ptr;
  s1 += wcsspn(s1, s2);
  if (!*s1) {
    *ptr = s1;
    return NULL;
  }
  wchar_t *end = s1 + wcscspn(s1, s2);
  if (*end)
    *end++ = 0;
  *ptr = end;
  return s1;
}

/// Return a pointer to the first C in the first N wide characters of S, or a
/// null pointer.
__attribute__((weak)) wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) {
  for (; n; --n, ++s)
    if (*s == c)
      return (wchar_t *)s;
  return NULL;
}

// Miscellaneous functions (7.29.4.6).

/// Return the number of wide characters before the null character of S.
__attribute__((weak)) size_t wcslen(const wchar_t *s) {
  const wchar_t *p = s;
  while (*p)
    ++p;
  return p - s;
}

/// Set the first N wide characters of S to C. Return S.
__attribute__((weak)) wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n) {
  wchar_t *d = s;
  for (; n; --n)
    *d++ = c;
  return s;
}

// Wide character time conversion (7.29.5).

/// Write the time in TIMEPTR to the wide string S as FORMAT tells, as
/// strftime does. Write not more than MAXSIZE wide characters, with the null
/// character. Return the number of wide characters without the null
/// character, or zero if the result does not fit.
__attribute__((weak)) size_t wcsftime(wchar_t *__restrict__ s, size_t maxsize,
                                      const wchar_t *__restrict__ format,
                                      const struct tm *__restrict__ timeptr) {
  size_t n = 0;
  while (*format) {
    if (*format != L'%' || !format[1]) {
      if (n + 1 >= maxsize)
        return 0;
      s[n++] = *format++;
      continue;
    }
    // Give one conversion specification, with its E or O modifier, to
    // strftime. All conversion characters are ASCII.
    char spec[4] = {'%', 0, 0, 0};
    unsigned len = 1;
    ++format;
    if ((*format == L'E' || *format == L'O') && format[1])
      spec[len++] = (char)*format++;
    spec[len] = *format > 0x7F ? '?' : (char)*format;
    ++format;
    // The longest conversion result is less than 32 characters.
    char buf[32];
    size_t got = strftime(buf, sizeof(buf), spec, timeptr);
    if (n + got >= maxsize)
      return 0;
    for (size_t i = 0; i < got; ++i)
      s[n++] = (unsigned char)buf[i];
  }
  if (n >= maxsize)
    return 0;
  s[n] = 0;
  return n;
}

// Single-byte and wide character conversion (7.29.6.1).

/// Return the wide character for the byte C, or WEOF if C is EOF.
__attribute__((weak)) wint_t btowc(int c) {
  return c == EOF ? WEOF : (wint_t)(unsigned char)c;
}

/// Return the byte for the wide character C, or EOF if C has no one-byte
/// form.
__attribute__((weak)) int wctob(wint_t c) {
  return (unsigned long)c <= MB_MAX_WC ? (int)c : EOF;
}

// Conversion state functions (7.29.6.2).

/// Return nonzero if PS is a null pointer or the initial conversion state.
/// The encoding has no other states.
__attribute__((weak)) int mbsinit(const mbstate_t *ps) {
  (void)ps;
  return 1;
}

// Restartable multibyte and wide character conversion (7.29.6.3).

/// Convert the multibyte character at S to a wide character in *PWC. Return
/// 0 for the null character, (size_t)-2 if N is zero, else 1. If S is a null
/// pointer, return 0.
__attribute__((weak)) size_t mbrtowc(wchar_t *__restrict__ pwc,
                                     const char *__restrict__ s, size_t n,
                                     mbstate_t *__restrict__ ps) {
  (void)ps;
  if (!s)
    return 0;
  if (!n)
    return (size_t)-2;
  wchar_t wc = (unsigned char)*s;
  if (pwc)
    *pwc = wc;
  return wc != 0;
}

/// Return the number of bytes in the multibyte character at S. Refer to
/// mbrtowc.
__attribute__((weak)) size_t mbrlen(const char *__restrict__ s, size_t n,
                                    mbstate_t *__restrict__ ps) {
  return mbrtowc(NULL, s, n, ps);
}

/// Convert the wide character WC to bytes at S. Return the number of bytes
/// (1), or (size_t)-1 and set errno to EILSEQ if WC has no multibyte form.
/// If S is a null pointer, return 1.
__attribute__((weak)) size_t wcrtomb(char *__restrict__ s, wchar_t wc,
                                     mbstate_t *__restrict__ ps) {
  (void)ps;
  if (!s)
    return 1;
  if ((unsigned long)wc > MB_MAX_WC) {
    errno = EILSEQ;
    return (size_t)-1;
  }
  *s = (char)wc;
  return 1;
}

// Restartable multibyte and wide string conversion (7.29.6.4).

/// Convert the multibyte string *SRC to not more than LEN wide characters at
/// DST. If DST is a null pointer, only count them. Return the number of wide
/// characters without the null character. Set *SRC to a null pointer if the
/// conversion reached the null character, else to the next byte.
__attribute__((weak)) size_t mbsrtowcs(wchar_t *__restrict__ dst,
                                       const char **__restrict__ src,
                                       size_t len, mbstate_t *__restrict__ ps) {
  (void)ps;
  const unsigned char *s = (const unsigned char *)*src;
  size_t n = 0;
  if (!dst) {
    while (s[n])
      ++n;
    return n;
  }
  for (; n < len; ++n) {
    if (!(dst[n] = s[n])) {
      *src = NULL;
      return n;
    }
  }
  *src = (const char *)(s + n);
  return n;
}

/// Convert the wide string *SRC to not more than LEN bytes at DST. If DST is
/// a null pointer, only count them. Return the number of bytes without the
/// null character, or (size_t)-1 and set errno to EILSEQ if a wide character
/// has no multibyte form. Set *SRC as mbsrtowcs does.
__attribute__((weak)) size_t wcsrtombs(char *__restrict__ dst,
                                       const wchar_t **__restrict__ src,
                                       size_t len, mbstate_t *__restrict__ ps) {
  (void)ps;
  const wchar_t *s = *src;
  size_t n = 0;
  for (; !dst || n < len; ++n) {
    wchar_t wc = s[n];
    if ((unsigned long)wc > MB_MAX_WC) {
      errno = EILSEQ;
      if (dst)
        *src = s + n;
      return (size_t)-1;
    }
    if (dst)
      dst[n] = (char)wc;
    if (!wc) {
      if (dst)
        *src = NULL;
      return n;
    }
  }
  *src = s + n;
  return n;
}

// Multibyte and wide character conversion (7.22.7).

/// Return the number of bytes in the multibyte character at S: 0 for the
/// null character, else 1. Return -1 if N is zero. If S is a null pointer,
/// return 0 (the encoding has no shift states).
__attribute__((weak)) int mblen(const char *s, size_t n) {
  return mbtowc(NULL, s, n);
}

/// Convert the multibyte character at S to a wide character in *PWC. Refer
/// to mblen for the return value.
__attribute__((weak)) int mbtowc(wchar_t *__restrict__ pwc,
                                 const char *__restrict__ s, size_t n) {
  if (!s)
    return 0;
  if (!n)
    return -1;
  return (int)mbrtowc(pwc, s, n, NULL);
}

/// Convert the wide character WC to bytes at S. Return 1, or -1 if WC has no
/// multibyte form. If S is a null pointer, return 0.
__attribute__((weak)) int wctomb(char *s, wchar_t wc) {
  if (!s)
    return 0;
  return (int)wcrtomb(s, wc, NULL);
}

// Multibyte and wide string conversion (7.22.8).

/// Convert the multibyte string S to not more than N wide characters at
/// PWCS. Return the number of wide characters without the null character.
__attribute__((weak)) size_t mbstowcs(wchar_t *__restrict__ pwcs,
                                      const char *__restrict__ s, size_t n) {
  const char *src = s;
  return mbsrtowcs(pwcs, &src, n, NULL);
}

/// Convert the wide string PWCS to not more than N bytes at S. Return the
/// number of bytes without the null character, or (size_t)-1 if a wide
/// character has no multibyte form.
__attribute__((weak)) size_t wcstombs(char *__restrict__ s,
                                      const wchar_t *__restrict__ pwcs,
                                      size_t n) {
  const wchar_t *src = pwcs;
  return wcsrtombs(s, &src, n, NULL);
}

// Restartable multibyte and Unicode character conversion (7.28.1).

/// Convert the multibyte character at S to a UTF-16 code unit in *PC16.
/// Refer to mbrtowc for the return value.
__attribute__((weak)) size_t mbrtoc16(char16_t *__restrict__ pc16,
                                      const char *__restrict__ s, size_t n,
                                      mbstate_t *__restrict__ ps) {
  wchar_t wc;
  size_t r = mbrtowc(&wc, s, n, ps);
  if (pc16 && s && r < (size_t)-2)
    *pc16 = (char16_t)wc;
  return r;
}

/// Convert the UTF-16 code unit C16 to bytes at S. Refer to wcrtomb. A
/// surrogate code unit has no multibyte form.
__attribute__((weak)) size_t c16rtomb(char *__restrict__ s, char16_t c16,
                                      mbstate_t *__restrict__ ps) {
  return wcrtomb(s, c16, ps);
}

/// Convert the multibyte character at S to a UTF-32 code unit in *PC32.
/// Refer to mbrtowc for the return value.
__attribute__((weak)) size_t mbrtoc32(char32_t *__restrict__ pc32,
                                      const char *__restrict__ s, size_t n,
                                      mbstate_t *__restrict__ ps) {
  wchar_t wc;
  size_t r = mbrtowc(&wc, s, n, ps);
  if (pc32 && s && r < (size_t)-2)
    *pc32 = wc;
  return r;
}

/// Convert the UTF-32 code unit C32 to bytes at S. Refer to wcrtomb.
__attribute__((weak)) size_t c32rtomb(char *__restrict__ s, char32_t c32,
                                      mbstate_t *__restrict__ ps) {
  return wcrtomb(s, c32, ps);
}
