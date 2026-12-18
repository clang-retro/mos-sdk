// Copyright 2022 LLVM-MOS Project
// Licensed under the Apache License, Version 2.0 with LLVM Exceptions.
// See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
// information.

// Utilities shared between disparate parts of the libc.

#ifndef _UTIL_H
#define _UTIL_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// State of a formatted input/output operation.
struct Status {
  signed char base; // base to which the value shall be converted
  uint16_t flags;   // flags and length modifiers
  size_t n;         // print: maximum characters to be written
                    // scan:  number matched conversion specifiers
  size_t i;         // number of characters read/written
  size_t current;   // number of characters read in current conversion
  char *s;          // *sprintf(): target buffer
                    // *sscanf():  source string
  size_t width;     // specified field width
  int prec;         // specified field precision
  FILE *stream;     // *fprintf() / *fscanf() stream
  va_list arg;      // argument stack
  unsigned char mode; // STATUS_WIDE and STATUS_ERROR flags
};

// The operation reads or writes wide characters: s points to wchar_t, and
// the stream is wide-oriented.
#define STATUS_WIDE 1
// An output error or an encoding error (EILSEQ) occurred.
#define STATUS_ERROR 2

// Return the digit for a character in the given base or -1 if invalid.
signed char __parse_digit(char c, char base);

// A simple base-10 only strtoui. Overflows are undefined behavior. If there are
// no digits, it returns zero.
unsigned __simple_strtoui(const char *__restrict__ nptr,
                          char **__restrict endptr);

#ifdef __cplusplus
}

namespace __impl {

/// Return the character C as a byte for the ASCII tests of <ctype.h>. A wide
/// character above 0x7F becomes 0x80, which is in no character class. This
/// lets one template parse both narrow and wide strings.
template <typename CharT> inline unsigned char to_ascii(CharT c) {
  if constexpr (sizeof(CharT) == 1)
    return (unsigned char)c;
  else
    return (unsigned long)c < 0x80 ? (unsigned char)c : 0x80;
}

/// Return the decimal number at *P, and move *P past it. Return zero if there
/// are no digits. CharT is char or wchar_t.
template <typename CharT> unsigned parse_uint(const CharT **p) {
  unsigned result = 0;
  for (; **p >= '0' && **p <= '9'; ++*p)
    result = result * 10 + (unsigned)(**p - '0');
  return result;
}

} // namespace __impl
#endif

#endif // _UTIL_H
