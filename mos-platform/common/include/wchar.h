// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <wchar.h> for the 6502 (ISO C11 7.29). Only the "C" locale is available.
// Its multibyte encoding uses one byte for each character: the byte B is the
// wide character B (0 to 255). Wide characters above 255 have no multibyte
// form, so a conversion of one to bytes fails with EILSEQ.

#ifndef _WCHAR_H_
#define _WCHAR_H_

#define __need_size_t
#define __need_wchar_t
#define __need_wint_t
#define __need_NULL
#include <stddef.h>

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __MBSTATE_T_DEFINED
#define __MBSTATE_T_DEFINED
// The encoding has no shift states, so a conversion state holds no data.
typedef unsigned long mbstate_t;
#endif

#ifndef WCHAR_MIN
#define WCHAR_MIN __WCHAR_MIN__
#endif
#ifndef WCHAR_MAX
#define WCHAR_MAX __WCHAR_MAX__
#endif
#ifndef WEOF
#define WEOF ((wint_t) - 1)
#endif

#ifndef _FILE_DEFINED
#define _FILE_DEFINED
struct _FILE;
typedef struct _FILE FILE;
#endif

struct tm;

// Formatted wide character input/output (7.29.2).
int fwprintf(FILE *__restrict__ stream, const wchar_t *__restrict__ format,
             ...);
int fwscanf(FILE *__restrict__ stream, const wchar_t *__restrict__ format, ...);
int swprintf(wchar_t *__restrict__ s, size_t n,
             const wchar_t *__restrict__ format, ...);
int swscanf(const wchar_t *__restrict__ s, const wchar_t *__restrict__ format,
            ...);
int vfwprintf(FILE *__restrict__ stream, const wchar_t *__restrict__ format,
              va_list arg);
int vfwscanf(FILE *__restrict__ stream, const wchar_t *__restrict__ format,
             va_list arg);
int vswprintf(wchar_t *__restrict__ s, size_t n,
              const wchar_t *__restrict__ format, va_list arg);
int vswscanf(const wchar_t *__restrict__ s, const wchar_t *__restrict__ format,
             va_list arg);
int vwprintf(const wchar_t *__restrict__ format, va_list arg);
int vwscanf(const wchar_t *__restrict__ format, va_list arg);
int wprintf(const wchar_t *__restrict__ format, ...);
int wscanf(const wchar_t *__restrict__ format, ...);

// Wide character input/output (7.29.3).
wint_t fgetwc(FILE *stream);
wchar_t *fgetws(wchar_t *__restrict__ s, int n, FILE *__restrict__ stream);
wint_t fputwc(wchar_t c, FILE *stream);
int fputws(const wchar_t *__restrict__ s, FILE *__restrict__ stream);
int fwide(FILE *stream, int mode);
wint_t getwc(FILE *stream);
wint_t getwchar(void);
wint_t putwc(wchar_t c, FILE *stream);
wint_t putwchar(wchar_t c);
wint_t ungetwc(wint_t c, FILE *stream);

// Numeric conversion (7.29.4.1).
double wcstod(const wchar_t *__restrict__ nptr, wchar_t **__restrict__ endptr);
float wcstof(const wchar_t *__restrict__ nptr, wchar_t **__restrict__ endptr);
long double wcstold(const wchar_t *__restrict__ nptr,
                    wchar_t **__restrict__ endptr);
long wcstol(const wchar_t *__restrict__ nptr, wchar_t **__restrict__ endptr,
            int base);
long long wcstoll(const wchar_t *__restrict__ nptr,
                  wchar_t **__restrict__ endptr, int base);
unsigned long wcstoul(const wchar_t *__restrict__ nptr,
                      wchar_t **__restrict__ endptr, int base);
unsigned long long wcstoull(const wchar_t *__restrict__ nptr,
                            wchar_t **__restrict__ endptr, int base);

// Wide string copying, concatenation, comparison and search (7.29.4.2-5).
wchar_t *wcscpy(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2);
wchar_t *wcsncpy(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2,
                 size_t n);
wchar_t *wmemcpy(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2,
                 size_t n);
wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2, size_t n);
wchar_t *wcscat(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2);
wchar_t *wcsncat(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2,
                 size_t n);
int wcscmp(const wchar_t *s1, const wchar_t *s2);
int wcscoll(const wchar_t *s1, const wchar_t *s2);
int wcsncmp(const wchar_t *s1, const wchar_t *s2, size_t n);
size_t wcsxfrm(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2,
               size_t n);
int wmemcmp(const wchar_t *s1, const wchar_t *s2, size_t n);
wchar_t *wcschr(const wchar_t *s, wchar_t c);
size_t wcscspn(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsrchr(const wchar_t *s, wchar_t c);
size_t wcsspn(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcstok(wchar_t *__restrict__ s1, const wchar_t *__restrict__ s2,
                wchar_t **__restrict__ ptr);
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n);
size_t wcslen(const wchar_t *s);
wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n);

// Wide character time conversion (7.29.5).
size_t wcsftime(wchar_t *__restrict__ s, size_t maxsize,
                const wchar_t *__restrict__ format,
                const struct tm *__restrict__ timeptr);

// Multibyte and wide character conversion (7.29.6).
wint_t btowc(int c);
int wctob(wint_t c);
int mbsinit(const mbstate_t *ps);
size_t mbrlen(const char *__restrict__ s, size_t n, mbstate_t *__restrict__ ps);
size_t mbrtowc(wchar_t *__restrict__ pwc, const char *__restrict__ s, size_t n,
               mbstate_t *__restrict__ ps);
size_t wcrtomb(char *__restrict__ s, wchar_t wc, mbstate_t *__restrict__ ps);
size_t mbsrtowcs(wchar_t *__restrict__ dst, const char **__restrict__ src,
                 size_t len, mbstate_t *__restrict__ ps);
size_t wcsrtombs(char *__restrict__ dst, const wchar_t **__restrict__ src,
                 size_t len, mbstate_t *__restrict__ ps);

#ifdef __cplusplus
}
#endif

#endif // not _WCHAR_H_
