// Wide formatted input/output (swprintf, swscanf), %ls and %lc in the
// narrow functions, and wcsftime.
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <uchar.h>
#include <wchar.h>
#include <wctype.h>

#include "wchar-test.h"

static void formatted(void) {
  wchar_t buf[64];
  int n = swprintf(buf, 64, L"%d|%5ls|%-3lc|%s|%c|%x|%%|%ls", 42, L"ab",
                   (wint_t)L'z', "narrow", 'c', 255, L"\x20AC");
  printf("swprintf %d\n", n);
  show("swprintf", buf);
  n = swprintf(buf, 4, L"%s", "toolong");
  printf("swprintf overflow %d\n", n < 0);
  n = swprintf(buf, 64, L"%.2ls %5.1ls|", L"abcdef", L"xyz");
  show("swprintf prec", buf);

  char nbuf[32];
  n = snprintf(nbuf, sizeof nbuf, "[%ls][%lc][%3lc]", L"wide", (wint_t)L'w',
               (wint_t)L'v');
  printf("snprintf %d %s\n", n, nbuf);
  errno = 0;
  n = snprintf(nbuf, sizeof nbuf, "%ls", L"\x20AC");
  printf("snprintf euro %d %d\n", n < 0, errno == EILSEQ);
  size_t small = 4;
  n = snprintf(nbuf, small, "%s", "abcdef");
  printf("snprintf trunc %d %s\n", n, nbuf);

  int a = 0;
  wchar_t ws[16];
  char cs[16];
  wchar_t wc1 = 0;
  n = swscanf(L"  17 word narrow Z rest", L"%d %ls %s %lc", &a, ws, cs, &wc1);
  printf("swscanf %d %d %s %c\n", n, a, cs, (char)wc1);
  show("swscanf ls", ws);
  n = swscanf(L"abc123", L"%l[a-z]%d", ws, &a);
  printf("swscanf scanset %d %d\n", n, a);
  show("swscanf set", ws);
  n = swscanf(L"x", L"%d", &a);
  printf("swscanf fail %d\n", n);
  n = swscanf(L"", L"%d", &a);
  printf("swscanf eof %d\n", n);
  n = sscanf("hi there", "%ls %2lc", ws, ws + 8);
  printf("sscanf %d %c%c\n", n, (char)ws[8], (char)ws[9]);
  show("sscanf ls", ws);
}

static void times(void) {
  struct tm tm = {0};
  tm.tm_year = 99;
  tm.tm_mon = 11;
  tm.tm_mday = 31;
  tm.tm_hour = 23;
  tm.tm_min = 59;
  tm.tm_sec = 58;
  tm.tm_wday = 5;
  tm.tm_yday = 364;
  wchar_t buf[64];
  size_t n = wcsftime(buf, 64, L"%Y-%m-%d %H:%M:%S %a %B %j %Ey %%", &tm);
  printf("wcsftime %u\n", (unsigned)n);
  show("wcsftime", buf);
  printf("wcsftime small %u\n", (unsigned)wcsftime(buf, 5, L"%Y-%m", &tm));
}

int main(void) {
  formatted();
  times();
  return 0;
}
