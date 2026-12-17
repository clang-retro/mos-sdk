// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <locale.h>: the "C" locale, which is the only locale.

#include <limits.h>
#include <locale.h>
#include <string.h>

static char c_name[] = "C";
static char empty[] = "";
static char point[] = ".";

static struct lconv c_lconv = {
    point, empty,    empty,    empty,    empty,    empty,    empty,    empty,
    empty, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
    empty, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
};

/// Select the locale LOCALE for CATEGORY. Only "C" is available.
__attribute__((weak)) char *setlocale(int category, const char *locale) {
  if (category < LC_ALL || category > LC_TIME)
    return NULL;
  if (!locale || !*locale || !strcmp(locale, "C") || !strcmp(locale, "POSIX"))
    return c_name;
  return NULL;
}

/// Return the numeric and monetary conventions of the "C" locale.
__attribute__((weak)) struct lconv *localeconv(void) { return &c_lconv; }
