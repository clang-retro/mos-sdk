// Wide character output to stdout. The program writes only wide
// characters, so stdout is wide-oriented from the start.
#include <stdio.h>
#include <wchar.h>

int main(void) {
  int before = fwide(stdout, 0);
  int after = fwide(stdout, 1);
  fwprintf(stdout, L"fwide %d %d %d\n", before, after > 0,
           fwide(stdout, -1) > 0);
  fputws(L"fputws ", stdout);
  putwc(L'p', stdout);
  fputwc(L'q', stdout);
  putwchar(L'\n');
  wprintf(L"wprintf %d %ls %s %5lc|\n", 7, L"wide", "narrow", (wint_t)L'c');
  wprintf(L"ungetwc %d\n", ungetwc(WEOF, stdin) == WEOF);
  return 0;
}
