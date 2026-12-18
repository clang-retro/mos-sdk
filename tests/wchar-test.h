// Shared helper for the wide character tests.
#ifndef WCHAR_TEST_H
#define WCHAR_TEST_H

#include <stdio.h>
#include <wchar.h>

// Print the wide string S as ASCII, with \x{N} for other characters.
static inline void show(const char *what, const wchar_t *s) {
  printf("%s: \"", what);
  for (; *s; ++s) {
    if (*s >= 0x20 && *s < 0x7F)
      putchar((char)*s);
    else
      printf("\\x{%lx}", (unsigned long)*s);
  }
  printf("\"\n");
}

#endif
