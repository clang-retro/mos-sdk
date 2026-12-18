// The wide numeric conversions: wcstol, wcstod and the others.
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

static void numbers(void) {
  wchar_t *end;
  long l = wcstol(L"  -1234xyz", &end, 10);
  printf("wcstol %ld end %c\n", l, (char)*end);
  printf("wcstol hex %ld oct %ld\n", wcstol(L"0x1F", NULL, 0),
         wcstol(L"017", NULL, 0));
  errno = 0;
  l = wcstol(L"99999999999999999999", &end, 10);
  printf("wcstol overflow %d %d\n", l == LONG_MAX, errno == ERANGE);
  printf("wcstoul %lu\n", wcstoul(L"4000000000", NULL, 10));
  long long ll = wcstoll(L"-9000000000000", NULL, 10);
  printf("wcstoll %ld%06ld\n", (long)(ll / 1000000), (long)-(ll % 1000000));
  unsigned long long ull = wcstoull(L"18446744073709551615", NULL, 10);
  printf("wcstoull %d\n", ull == 18446744073709551615ULL);
  printf("wcstoimax %d wcstoumax %d\n", wcstoimax(L"-77", NULL, 10) == -77,
         wcstoumax(L"ff", NULL, 16) == 255);
  l = wcstol(L"none", &end, 10);
  printf("wcstol none %ld %c\n", l, (char)*end);
  double d = wcstod(L" 3.25e2rest", &end);
  printf("wcstod %d end %c\n", d == 325.0, (char)*end);
  printf("wcstof %d wcstold %d\n", wcstof(L"0.5", NULL) == 0.5f,
         wcstold(L"-0x1.8p1", NULL) == -3.0L);
  d = wcstod(L"INFINITY", &end);
  printf("wcstod inf %d %d\n", d > 1e308, *end == 0);
  d = wcstod(L"\x2212"
             L"1",
             &end);
  printf("wcstod non-ascii %d %d\n", d == 0, *end == 0x2212);
}

int main(void) {
  numbers();
  return 0;
}
