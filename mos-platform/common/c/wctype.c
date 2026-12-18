// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Wide character classification and case mapping (ISO C11 7.30) for the "C"
// locale. The classes and mappings agree with <ctype.h>: they apply to the
// ASCII characters only.

#include <wctype.h>

#include <ctype.h>
#include <string.h>

/// Return WC as an argument for <ctype.h>. A wide character that is not
/// ASCII becomes 0x80, which is in no class.
static int ascii(wint_t wc) {
  return (unsigned long)wc < 0x80 ? (int)wc : 0x80;
}

/// Return nonzero if WC is a letter or a digit.
__attribute__((weak)) int iswalnum(wint_t wc) { return isalnum(ascii(wc)); }

/// Return nonzero if WC is a letter.
__attribute__((weak)) int iswalpha(wint_t wc) { return isalpha(ascii(wc)); }

/// Return nonzero if WC is a space or a horizontal tab.
__attribute__((weak)) int iswblank(wint_t wc) { return isblank(ascii(wc)); }

/// Return nonzero if WC is a control character.
__attribute__((weak)) int iswcntrl(wint_t wc) { return iscntrl(ascii(wc)); }

/// Return nonzero if WC is a decimal digit.
__attribute__((weak)) int iswdigit(wint_t wc) { return isdigit(ascii(wc)); }

/// Return nonzero if WC is a printing character other than space.
__attribute__((weak)) int iswgraph(wint_t wc) { return isgraph(ascii(wc)); }

/// Return nonzero if WC is a lowercase letter.
__attribute__((weak)) int iswlower(wint_t wc) { return islower(ascii(wc)); }

/// Return nonzero if WC is a printing character, space included.
__attribute__((weak)) int iswprint(wint_t wc) { return isprint(ascii(wc)); }

/// Return nonzero if WC is a punctuation character.
__attribute__((weak)) int iswpunct(wint_t wc) { return ispunct(ascii(wc)); }

/// Return nonzero if WC is a white-space character.
__attribute__((weak)) int iswspace(wint_t wc) { return isspace(ascii(wc)); }

/// Return nonzero if WC is an uppercase letter.
__attribute__((weak)) int iswupper(wint_t wc) { return isupper(ascii(wc)); }

/// Return nonzero if WC is a hexadecimal digit.
__attribute__((weak)) int iswxdigit(wint_t wc) { return isxdigit(ascii(wc)); }

// The class names for wctype, in the order of the wctype_t values 1 to 12.
static const char class_names[][7] = {
    "alnum", "alpha", "blank", "cntrl", "digit", "graph",
    "lower", "print", "punct", "space", "upper", "xdigit",
};

/// Return the character class with the name PROPERTY, or 0 if there is no
/// such class.
__attribute__((weak)) wctype_t wctype(const char *property) {
  for (unsigned i = 0; i < sizeof(class_names) / sizeof(class_names[0]); ++i)
    if (!strcmp(property, class_names[i]))
      return (wctype_t)(i + 1);
  return 0;
}

/// Return nonzero if WC is in the character class DESC from wctype.
__attribute__((weak)) int iswctype(wint_t wc, wctype_t desc) {
  switch (desc) {
  case 1:
    return iswalnum(wc);
  case 2:
    return iswalpha(wc);
  case 3:
    return iswblank(wc);
  case 4:
    return iswcntrl(wc);
  case 5:
    return iswdigit(wc);
  case 6:
    return iswgraph(wc);
  case 7:
    return iswlower(wc);
  case 8:
    return iswprint(wc);
  case 9:
    return iswpunct(wc);
  case 10:
    return iswspace(wc);
  case 11:
    return iswupper(wc);
  case 12:
    return iswxdigit(wc);
  default:
    return 0;
  }
}

/// Return the lowercase letter for WC if WC is an uppercase letter, else WC.
__attribute__((weak)) wint_t towlower(wint_t wc) {
  return iswupper(wc) ? wc | 0x20 : wc;
}

/// Return the uppercase letter for WC if WC is a lowercase letter, else WC.
__attribute__((weak)) wint_t towupper(wint_t wc) {
  return iswlower(wc) ? wc & ~(wint_t)0x20 : wc;
}

/// Return the case mapping with the name PROPERTY ("tolower" is 1, "toupper"
/// is 2), or 0 if there is no such mapping.
__attribute__((weak)) wctrans_t wctrans(const char *property) {
  if (!strcmp(property, "tolower"))
    return 1;
  if (!strcmp(property, "toupper"))
    return 2;
  return 0;
}

/// Map WC with the case mapping DESC from wctrans. Return WC if DESC is 0.
__attribute__((weak)) wint_t towctrans(wint_t wc, wctrans_t desc) {
  if (desc == 1)
    return towlower(wc);
  if (desc == 2)
    return towupper(wc);
  return wc;
}
