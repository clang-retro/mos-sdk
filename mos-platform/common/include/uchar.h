// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <uchar.h> for the 6502 (ISO C11 7.28). The "C" locale uses one byte for
// each character: the byte B is the code point B (0 to 255). A code point
// above 255 has no multibyte form, so c16rtomb and c32rtomb fail with EILSEQ
// for it.

#ifndef _UCHAR_H_
#define _UCHAR_H_

#define __need_size_t
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __MBSTATE_T_DEFINED
#define __MBSTATE_T_DEFINED
// The encoding has no shift states, so a conversion state holds no data.
typedef unsigned long mbstate_t;
#endif

#ifndef __cplusplus
typedef __CHAR16_TYPE__ char16_t;
typedef __CHAR32_TYPE__ char32_t;
#endif

size_t mbrtoc16(char16_t *__restrict__ pc16, const char *__restrict__ s,
                size_t n, mbstate_t *__restrict__ ps);
size_t c16rtomb(char *__restrict__ s, char16_t c16, mbstate_t *__restrict__ ps);
size_t mbrtoc32(char32_t *__restrict__ pc32, const char *__restrict__ s,
                size_t n, mbstate_t *__restrict__ ps);
size_t c32rtomb(char *__restrict__ s, char32_t c32, mbstate_t *__restrict__ ps);

#ifdef __cplusplus
}
#endif

#endif // not _UCHAR_H_
