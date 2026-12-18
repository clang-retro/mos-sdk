// Copyright 2024 LLVM-MOS Project
// Licensed under the Apache License, Version 2.0 with LLVM Exceptions.
// See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
// information.

#include <stdio.h>

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <type_traits>
#include <wchar.h>

#include "util.h"
#include "varint.h"

// Originally from the Public Domain C Library (PDCLib)

using namespace __impl;

namespace {

/* Using an integer's bits as flags for both the conversion flags and length
 modifiers.
*/
#define E_suppressed 1 << 0

/// The type of one input character or EOF: int for the scanf family, long
/// for the wscanf family (CharT is wchar_t).
template <typename CharT>
using Int = std::conditional_t<sizeof(CharT) == 1, int, long>;

/// Return the input character C as an argument for <ctype.h>. A wide
/// character that is not ASCII becomes 0x80, which is in no class.
template <typename CharT> int ascii(Int<CharT> c) {
  if constexpr (sizeof(CharT) == 1)
    return c;
  else
    return (unsigned long)c < 0x80 ? (int)c : 0x80;
}

/// Return the format character C as a nonnegative code.
template <typename CharT> Int<CharT> code(CharT c) {
  if constexpr (sizeof(CharT) == 1)
    return (unsigned char)c;
  else
    return (Int<CharT>)c;
}

/* Helper function to get a character from the string or stream, whatever is
   used for input. When reading from a string, returns EOF on end-of-string
   so that handling of the return value can be uniform for both streams and
   strings.
*/
template <typename CharT> Int<CharT> get(Status *status) {
  Int<CharT> rc = EOF;

  if (status->stream) {
    if constexpr (sizeof(CharT) == 1)
      rc = getc(status->stream);
    else
      rc = getwc(status->stream);
  } else {
    const CharT *s = (const CharT *)status->s;
    if (*s != 0) {
      rc = code(*s);
      status->s += sizeof(CharT);
    }
  }

  if (rc != EOF) {
    status->i++;
    status->current++;
  }

  return rc;
}

/* Helper function to put a read character back into the string or stream,
   whatever is used for input.
*/
template <typename CharT> void unget(Int<CharT> c, Status *status) {
  if (status->stream) {
    if constexpr (sizeof(CharT) == 1)
      ungetc(c, status->stream); /* TODO: Error? */
    else
      ungetwc(c, status->stream);
  } else {
    status->s -= sizeof(CharT);
  }

  status->i--;
  status->current--;
}

/* Helper function to check if a character is part of a given scanset */
template <typename CharT>
bool in_scanset(const CharT *scanlist, const CharT *end_scanlist,
                Int<CharT> rc) {
  /* SOLAR */
  Int<CharT> previous = -1;

  while (scanlist != end_scanlist) {
    if (*scanlist == '-' && previous != -1) {
      /* possible scangroup ("a-z") */
      if (++scanlist == end_scanlist) {
        /* '-' at end of scanlist does not describe a scangroup */
        return rc == '-';
      }

      while (++previous <= code(*scanlist))
        if (previous == rc)
          return true;

      previous = -1;
    } else {
      /* not a scangroup, check verbatim */
      if (rc == code(*scanlist))
        return true;

      previous = code(*scanlist++);
    }
  }

  return false;
}

/// Store the input character RC at *DST and move *DST past it. WIDE selects
/// a wchar_t target; else RC must have a one-byte form. Return false (and
/// set errno to EILSEQ) if it has none.
template <typename CharT> bool store(void **dst, bool wide, Int<CharT> rc) {
  if (wide) {
    wchar_t *d = (wchar_t *)*dst;
    *d++ = (wchar_t)rc;
    *dst = d;
    return true;
  }
  if constexpr (sizeof(CharT) > 1) {
    if ((unsigned long)rc > 0xFF) {
      errno = EILSEQ;
      return false;
    }
  }
  char *d = (char *)*dst;
  *d++ = (char)rc;
  *dst = d;
  return true;
}

/// Write a null character at DST, which is wchar_t if WIDE, else char.
void store_null(void *dst, bool wide) {
  if (wide)
    *(wchar_t *)dst = 0;
  else
    *(char *)dst = '\0';
}

/// Read the input item for the conversion specification at SPEC, which
/// starts with '%'. Return the position after it, SPEC if it is not valid,
/// or a null pointer on a matching or input failure. CharT is char for the
/// scanf family and wchar_t for the wscanf family.
template <typename CharT> const CharT *scan(const CharT *spec, Status *status) {
  /* generic input character */
  Int<CharT> rc;
  const CharT *prev_spec;
  const CharT *orig_spec = spec;
  bool value_parsed;

  if (*++spec == '%') {
    /* %% -> match single '%' */
    rc = get<CharT>(status);

    switch (rc) {
    case EOF:
      /* input error */
      if (status->n == 0)
        status->n = -1;
      return NULL;

    case '%':
      return ++spec;

    default:
      unget<CharT>(rc, status);
      break;
    }
  }

  /* Initializing status structure */
  status->flags = 0;
  status->base = -1;
  status->current = 0;
  status->width = 0;
  status->prec = 0;

  /* '*' suppresses assigning parsed value to variable */
  if (*spec == '*') {
    status->flags |= E_suppressed;
    ++spec;
  }

  /* If a width is given, __simple__strtoui() will return its value. If not
     given, it returns zero. In both cases, endptr will point to the rest of the
     conversion specifier - just what we need.
  */
  prev_spec = spec;
  status->width = parse_uint(&spec);

  if (spec == prev_spec)
    status->width = SIZE_MAX;

  /* Optional length modifier
     We step one character ahead in any case, and step back only if we find
     there has been no length modifier (or step ahead another character if it
     has been "hh" or "ll").
  */
  size_t size = sizeof(int);
  switch (*spec++) {
  case 'h':
    if (*spec == 'h') {
      /* hh -> char */
      size = sizeof(char);
      ++spec;
    } else {
      /* h -> short == int */
    }
    break;

  case 'l':
    if (*spec == 'l') {
      size = sizeof(long long);
      /* ll -> long long */
      ++spec;
    } else {
      /* l -> long */
      size = sizeof(long);
    }
    break;

  case 'j':
    /* j -> intmax_t, which might or might not be long long */
    size = sizeof(long long);
    break;

  case 'z':
    /* z -> size_t == unsigned */
    break;

  case 't':
    /* t -> ptrdiff_t == int */
    break;

  case 'L':
    /* L -> long double == double */
    break;

  default:
    --spec;
    break;
  }

  /* Conversion specifier */

  /* whether valid input had been parsed */
  value_parsed = false;

  /* %lc, %ls and %l[ store wide characters. */
  const bool wide = size == sizeof(long);

  switch (*spec) {
  case 'u':
  case 'd':
    status->base = 10;
    break;

  case 'i':
    status->base = 0;
    break;

  case 'o':
    status->base = 8;
    break;

  case 'x':
    status->base = 16;
    break;

  case 'f':
  case 'F':
  case 'e':
  case 'E':
  case 'g':
  case 'G':
  case 'a':
  case 'A':
    break;

  case 'c': {
    void *c = NULL;

    if (!(status->flags & E_suppressed))
      c = va_arg(status->arg, void *);

    /* for %c, default width is one */
    if (status->width == SIZE_MAX)
      status->width = 1;

    /* reading until width reached or input exhausted */
    while (status->current < status->width &&
           (rc = get<CharT>(status)) != EOF) {
      if (c != NULL && !store<CharT>(&c, wide, rc))
        return NULL;

      value_parsed = true;
    }

    /* width or input exhausted */
    if (value_parsed) {
      if (c != NULL)
        ++status->n;
      return ++spec;
    } else {
      /* input error, no character read */
      if (status->n == 0)
        status->n = -1;
      return NULL;
    }
  }

  case 's': {
    void *c = NULL;

    if (!(status->flags & E_suppressed))
      c = va_arg(status->arg, void *);

    while (status->current < status->width &&
           (rc = get<CharT>(status)) != EOF) {
      if (isspace(ascii<CharT>(rc))) {
        unget<CharT>(rc, status);

        if (value_parsed) {
          /* matching sequence terminated by whitespace */
          if (c != NULL) {
            store_null(c, wide);
            ++status->n;
          }

          return ++spec;
        } else {
          /* matching error */
          return NULL;
        }
      } else {
        /* match */
        if (c != NULL && !store<CharT>(&c, wide, rc))
          return NULL;

        value_parsed = true;
      }
    }

    /* width or input exhausted */
    if (value_parsed) {
      if (c != NULL) {
        store_null(c, wide);
        ++status->n;
      }

      return ++spec;
    } else {
      /* input error, no character read */
      if (status->n == 0)
        status->n = -1;
      return NULL;
    }
  }

  case '[': {
    const CharT *endspec = spec;
    bool negative_scanlist = false;
    void *c = NULL;

    if (!(status->flags & E_suppressed))
      c = va_arg(status->arg, void *);

    if (*++endspec == '^') {
      negative_scanlist = true;
      ++endspec;
    }

    spec = endspec;

    do {
      /* TODO: This can run beyond a malformed format string */
      ++endspec;
    } while (*endspec != ']');

    /* read according to scanlist, equiv. to %s above */
    while (status->current < status->width &&
           (rc = get<CharT>(status)) != EOF) {
      if (negative_scanlist) {
        if (in_scanset(spec, endspec, rc)) {
          unget<CharT>(rc, status);
          break;
        }
      } else {
        if (!in_scanset(spec, endspec, rc)) {
          unget<CharT>(rc, status);
          break;
        }
      }

      if (c != NULL && !store<CharT>(&c, wide, rc))
        return NULL;
      value_parsed = true;
    }

    /* width or input exhausted */
    if (value_parsed) {
      if (c != NULL) {
        store_null(c, wide);
        ++status->n;
      }

      return ++endspec;
    } else {
      if (status->n == 0)
        status->n = -1;
      return NULL;
    }
  }

  case 'p':
    status->base = 16;
    break;

  case 'n': {
    if (!(status->flags & E_suppressed)) {
      int *val = va_arg(status->arg, int *);
      *val = status->i;
    }

    return ++spec;
  }

  default:
    /* No conversion specifier. Bad conversion. */
    return orig_spec;
  }

  if (status->base != -1) {
    /* integer conversion */
    char space[sizeof(BigInt<sizeof(long long)>)];

    VarInt &value = VarInt::make(space, size);
    value.zero();

    bool prefix_parsed = false;
    signed char sign = 0;

    while (status->current < status->width &&
           (rc = get<CharT>(status)) != EOF) {
      if (isspace(ascii<CharT>(rc))) {
        if (sign) {
          /* matching sequence terminated by whitespace */
          unget<CharT>(rc, status);
          break;
        } else {
          /* leading whitespace not counted against width */
          status->current--;
        }
      } else {
        if (!sign) {
          /* no sign parsed yet */
          switch (rc) {
          case '-':
            sign = -1;
            break;

          case '+':
            sign = 1;
            break;

          default:
            /* not a sign; put back character */
            sign = 1;
            unget<CharT>(rc, status);
            break;
          }
        } else {
          if (!prefix_parsed) {
            /* no prefix (0x... for hex, 0... for octal) parsed yet */
            prefix_parsed = true;

            if (rc != '0') {
              /* not a prefix; if base not yet set, set to decimal */
              if (status->base == 0) {
                status->base = 10;
              }

              unget<CharT>(rc, status);
            } else {
              /* starts with zero, so it might be a prefix. */
              /* check what follows next (might be 0x...) */
              if (status->current < status->width &&
                  (rc = get<CharT>(status)) != EOF) {
                if (tolower(ascii<CharT>(rc)) == 'x') {
                  /* 0x... would be prefix for hex base... */
                  if ((status->base == 0) || (status->base == 16)) {
                    status->base = 16;
                  } else {
                    /* ...unless already set to other value */
                    unget<CharT>(rc, status);
                    value_parsed = true;
                  }
                } else {
                  /* 0... but not 0x.... would be octal prefix */
                  unget<CharT>(rc, status);

                  if (status->base == 0)
                    status->base = 8;

                  /* in any case we have read a zero */
                  value_parsed = true;
                }
              } else {
                /* failed to read beyond the initial zero */
                value_parsed = true;
                break;
              }
            }
          } else {
            signed char digit = __parse_digit(ascii<CharT>(rc), status->base);

            if (digit < 0) {
              /* end of input item */
              unget<CharT>(rc, status);
              break;
            }

            value *= status->base;
            value += digit;
            value_parsed = true;
          }
        }
      }
    }

    /* width or input exhausted, or non-matching character */
    if (!value_parsed) {
      /* out of input before anything could be parsed - input error */
      /* FIXME: if first character does not match, value_parsed is not set - but
       * it is NOT an input error */
      if (status->n == 0 && rc == EOF)
        status->n = -1;

      return NULL;
    }

    /* convert value to target type and assign to parameter */
    if (!(status->flags & E_suppressed)) {
      if (sign == -1)
        value.negate();
      // Undefined behavior, but should be fine; we're the compiler.
      void *dst = va_arg(status->arg, void *);
      memcpy(dst, value.bytes(), value.size());
      ++status->n;
    }

    return ++spec;
  }

  /* TODO: Floats. */
  return NULL;
}

/// Read input as FORMAT tells, from the stream or string in STATUS. Return
/// the number of assigned items, or EOF if an input failure occurs before
/// the first conversion. CharT is char for the scanf family and wchar_t for
/// the wscanf family.
template <typename CharT> int scan_from(const CharT *format, Status *status) {
  status->base = 0;
  status->flags = 0;
  status->n = 0;
  status->i = 0;
  status->width = 0;
  status->prec = EOF;
  status->mode = sizeof(CharT) > 1 ? STATUS_WIDE : 0;

  while (*format != 0) {
    const CharT *rc;

    if ((*format != '%') || ((rc = scan(format, status)) == format)) {
      Int<CharT> c;

      /* No conversion specifier, match verbatim */
      if (isspace(ascii<CharT>(code(*format)))) {
        /* Whitespace char in format string: Skip all whitespaces */
        /* No whitespaces in input does not result in matching error */
        while ((c = get<CharT>(status)) != EOF && isspace(ascii<CharT>(c)))
          ;
        if (c != EOF)
          unget<CharT>(c, status);
      } else {
        /* Non-whitespace char in format string: Match verbatim */
        if ((c = get<CharT>(status)) != code(*format)) {
          if (c != EOF) {
            /* Matching error */
            unget<CharT>(c, status);
          } else if (status->n == 0) {
            /* Early input error */
            va_end(status->arg);
            return EOF;
          }

          va_end(status->arg);
          return status->n;
        }
      }

      ++format;
    } else {
      /* NULL return code indicates matching error */
      if (rc == NULL) {
        if (!status->stream && *(const CharT *)status->s == '\n' &&
            status->n == 0)
          status->n = EOF;
        break;
      }

      /* Continue parsing after conversion specifier */
      format = rc;
    }
  }

  va_end(status->arg);
  return status->n;
}

/// Read input from STREAM as FORMAT tells. Refer to scan_from.
template <typename CharT>
int scan_stream(FILE *stream, const CharT *format, va_list arg) {
  Status status;
  status.s = NULL;
  status.stream = stream;
  va_copy(status.arg, arg);
  return scan_from(format, &status);
}

/// Read input from the string S as FORMAT tells. Refer to scan_from.
template <typename CharT>
int scan_string(const CharT *s, const CharT *format, va_list arg) {
  Status status;
  status.s = (char *)s;
  status.stream = NULL;
  va_copy(status.arg, arg);
  return scan_from(format, &status);
}

} // namespace

extern "C" {

/// Read input from STREAM as FORMAT tells. Return the number of assigned
/// items, or EOF on an early input failure.
int fscanf(FILE *__restrict__ stream, const char *__restrict__ format, ...) {
  int rc;
  va_list ap;
  va_start(ap, format);
  rc = vfscanf(stream, format, ap);
  va_end(ap);
  return rc;
}

/// Read input from stdin as FORMAT tells. Refer to fscanf.
int scanf(const char *__restrict__ format, ...) {
  int rc;
  va_list ap;
  va_start(ap, format);
  rc = vfscanf(stdin, format, ap);
  va_end(ap);
  return rc;
}

/// Read input from the string S as FORMAT tells. Refer to fscanf.
int sscanf(const char *__restrict__ s, const char *__restrict__ format, ...) {
  int rc;
  va_list ap;
  va_start(ap, format);
  rc = vsscanf(s, format, ap);
  va_end(ap);
  return rc;
}

/// Read input from STREAM as FORMAT tells, with the arguments in ARG. Refer
/// to fscanf.
int vfscanf(FILE *__restrict__ stream, const char *__restrict__ format,
            va_list arg) {
  return scan_stream(stream, format, arg);
}

/// Read input from stdin as FORMAT tells, with the arguments in ARG. Refer
/// to fscanf.
int vscanf(const char *__restrict__ format, va_list arg) {
  return vfscanf(stdin, format, arg);
}

/// Read input from the string S as FORMAT tells, with the arguments in ARG.
/// Refer to fscanf.
int vsscanf(const char *__restrict__ s, const char *__restrict__ format,
            va_list arg) {
  return scan_string(s, format, arg);
}

/// Read wide input from STREAM as the wide FORMAT tells, with the arguments
/// in ARG. Return the number of assigned items, or EOF on an early input
/// failure.
__attribute__((weak)) int vfwscanf(FILE *__restrict__ stream,
                                   const wchar_t *__restrict__ format,
                                   va_list arg) {
  return scan_stream(stream, format, arg);
}

/// Read wide input from STREAM as the wide FORMAT tells. Refer to vfwscanf.
__attribute__((weak)) int fwscanf(FILE *__restrict__ stream,
                                  const wchar_t *__restrict__ format, ...) {
  va_list ap;
  va_start(ap, format);
  int rc = vfwscanf(stream, format, ap);
  va_end(ap);
  return rc;
}

/// Read wide input from stdin as the wide FORMAT tells, with the arguments
/// in ARG. Refer to vfwscanf.
__attribute__((weak)) int vwscanf(const wchar_t *__restrict__ format,
                                  va_list arg) {
  return vfwscanf(stdin, format, arg);
}

/// Read wide input from stdin as the wide FORMAT tells. Refer to vfwscanf.
__attribute__((weak)) int wscanf(const wchar_t *__restrict__ format, ...) {
  va_list ap;
  va_start(ap, format);
  int rc = vfwscanf(stdin, format, ap);
  va_end(ap);
  return rc;
}

/// Read input from the wide string S as the wide FORMAT tells, with the
/// arguments in ARG. Refer to vfwscanf.
__attribute__((weak)) int vswscanf(const wchar_t *__restrict__ s,
                                   const wchar_t *__restrict__ format,
                                   va_list arg) {
  return scan_string(s, format, arg);
}

/// Read input from the wide string S as the wide FORMAT tells. Refer to
/// vfwscanf.
__attribute__((weak)) int swscanf(const wchar_t *__restrict__ s,
                                  const wchar_t *__restrict__ format, ...) {
  va_list ap;
  va_start(ap, format);
  int rc = vswscanf(s, format, ap);
  va_end(ap);
  return rc;
}

} // extern "C"
