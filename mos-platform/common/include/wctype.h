// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <wctype.h> for the 6502 (ISO C11 7.30). Only the "C" locale is available.
// The classes and case mappings agree with <ctype.h>: they apply to the
// ASCII characters only. All other wide characters are in no class and have
// no case mapping.

#ifndef _WCTYPE_H_
#define _WCTYPE_H_

#define __need_wint_t
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef WEOF
#define WEOF ((wint_t) - 1)
#endif

// A character class from wctype: 0 is not valid, 1 to 12 are the classes in
// the order of the isw* functions below.
typedef unsigned char wctype_t;
// A case mapping from wctrans: 0 is not valid, 1 is "tolower", 2 is
// "toupper".
typedef unsigned char wctrans_t;

int iswalnum(wint_t wc);
int iswalpha(wint_t wc);
int iswblank(wint_t wc);
int iswcntrl(wint_t wc);
int iswdigit(wint_t wc);
int iswgraph(wint_t wc);
int iswlower(wint_t wc);
int iswprint(wint_t wc);
int iswpunct(wint_t wc);
int iswspace(wint_t wc);
int iswupper(wint_t wc);
int iswxdigit(wint_t wc);
int iswctype(wint_t wc, wctype_t desc);
wctype_t wctype(const char *property);
wint_t towlower(wint_t wc);
wint_t towupper(wint_t wc);
wint_t towctrans(wint_t wc, wctrans_t desc);
wctrans_t wctrans(const char *property);

#ifdef __cplusplus
}
#endif

#endif // not _WCTYPE_H_
