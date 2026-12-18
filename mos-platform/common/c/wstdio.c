// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Wide character input/output (ISO C11 7.29.3) for the "C" locale, where
// the byte B is the wide character B.
//
// fgetwc, fputwc and fwide here are for the minimal stdio, and are weak.
// The full stdio (stdio-full.c) replaces them with versions that keep the
// orientation of each stream. The other functions here use those three, so
// they work with both.

#include <wchar.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

// The orientations of stdin, stdout and stderr for the minimal stdio: less
// than zero is byte, more than zero is wide.
static signed char orientation[3];

/// Set the orientation of STREAM if it has none: wide if MODE is more than
/// zero, byte if MODE is less than zero. Return more than zero if STREAM is
/// wide-oriented, less than zero if it is byte-oriented, else zero.
__attribute__((weak)) int fwide(FILE *stream, int mode) {
  uintptr_t i = (uintptr_t)stream - 1;
  if (i >= sizeof(orientation))
    return 0;
  if (!orientation[i] && mode)
    orientation[i] = mode > 0 ? 1 : -1;
  return orientation[i];
}

/// Read the next byte from STREAM and return it as a wide character. Return
/// WEOF at end of file or on a read error.
__attribute__((weak)) wint_t fgetwc(FILE *stream) {
  fwide(stream, 1);
  return btowc(fgetc(stream));
}

/// Write the wide character C to STREAM. Return C, or WEOF on a write error.
/// If C has no multibyte form, set errno to EILSEQ and return WEOF.
__attribute__((weak)) wint_t fputwc(wchar_t c, FILE *stream) {
  fwide(stream, 1);
  int b = wctob(c);
  if (b == EOF) {
    errno = EILSEQ;
    return WEOF;
  }
  return fputc(b, stream) == EOF ? WEOF : c;
}

/// Read wide characters from STREAM to S, until a new-line character, end of
/// file or N - 1 characters. Write a null character after them. Return S, or
/// a null pointer if nothing was read or a read error occurred.
__attribute__((weak)) wchar_t *fgetws(wchar_t *__restrict__ s, int n,
                                      FILE *__restrict__ stream) {
  wchar_t *d = s;
  if (n <= 0)
    return NULL;
  for (; n > 1; --n) {
    wint_t c = fgetwc(stream);
    if (c == WEOF) {
      if (d == s || ferror(stream))
        return NULL;
      break;
    }
    *d++ = (wchar_t)c;
    if (c == L'\n')
      break;
  }
  *d = 0;
  return s;
}

/// Write the wide string S to STREAM. Return 0, or EOF on an error.
__attribute__((weak)) int fputws(const wchar_t *__restrict__ s,
                                 FILE *__restrict__ stream) {
  for (; *s; ++s)
    if (fputwc(*s, stream) == WEOF)
      return EOF;
  return 0;
}

/// Read the next wide character from STREAM. Refer to fgetwc.
__attribute__((weak)) wint_t getwc(FILE *stream) { return fgetwc(stream); }

/// Read the next wide character from stdin. Refer to fgetwc.
__attribute__((weak)) wint_t getwchar(void) { return fgetwc(stdin); }

/// Write the wide character C to STREAM. Refer to fputwc.
__attribute__((weak)) wint_t putwc(wchar_t c, FILE *stream) {
  return fputwc(c, stream);
}

/// Write the wide character C to stdout. Refer to fputwc.
__attribute__((weak)) wint_t putwchar(wchar_t c) { return fputwc(c, stdout); }

/// Push the wide character C back to STREAM, so that the next read gets it.
/// Return C, or WEOF if C is WEOF, has no one-byte form or cannot be pushed.
__attribute__((weak)) wint_t ungetwc(wint_t c, FILE *stream) {
  int b = wctob(c);
  if (b == EOF || ungetc(b, stream) == EOF)
    return WEOF;
  return c;
}
