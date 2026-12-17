// The C11 library parts added after the import: <time.h>, <locale.h>,
// strcoll and strxfrm, and static_assert.
#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static_assert(sizeof(char) == 1, "char is one byte");

// Print the conversions of strftime for the UTC time T.
static void show(time_t t) {
  char buf[200];
  struct tm *tm = gmtime(&t);
  strftime(buf, sizeof buf,
           "%Y-%m-%d %H:%M:%S|%a %A %b %B %h|%C %y %j %e|%I %p %u %w|"
           "%U %W %V %G %g|%D %F %R %T %r|%x %X|%c|%%|%Ey %Od",
           tm);
  printf("%s\n", buf);
}

int main(void) {
  // Some dates with different ISO 8601 weeks.
  static const time_t times[] = {
      0,          951782400,  1104451200,   1104537600,     1230508800,
      1262476800, 2147483647, 4102444799LL, -86400LL * 365, 1700000000,
  };
  for (unsigned i = 0; i < sizeof times / sizeof times[0]; i++)
    show(times[i]);

  struct tm tm = {0};
  tm.tm_year = 124; // 2024
  tm.tm_mon = 13;   // February 2025
  tm.tm_mday = 30;  // March 2
  tm.tm_hour = 25;  // March 3, 01:00
  tm.tm_min = -30;  // 00:30
  tm.tm_sec = 61;
  time_t t = mktime(&tm);
  printf("mktime %ld%09ld %d-%02d-%02d %02d:%02d:%02d wday %d yday %d\n",
         (long)(t / 1000000000), (long)(t % 1000000000), tm.tm_year + 1900,
         tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec,
         tm.tm_wday, tm.tm_yday);
  printf("%s", asctime(gmtime(&t)));
  t = 1;
  printf("difftime %ld\n", (long)difftime(t + 90, t));
  char small[4];
  printf("strftime small %u\n",
         (unsigned)strftime(small, sizeof small, "%Y", gmtime(&t)));

  printf("setlocale %s %s %s\n", setlocale(LC_ALL, NULL),
         setlocale(LC_ALL, "C"), setlocale(LC_NUMERIC, "") ? "yes" : "no");
  struct lconv *lc = localeconv();
  printf("decimal_point [%s] thousands_sep [%s]\n", lc->decimal_point,
         lc->thousands_sep);

  printf("strcoll %d %d %d\n", strcoll("abc", "abd") < 0, strcoll("b", "a") > 0,
         strcoll("same", "same"));
  char x[8];
  printf("strxfrm %u %s %u\n", (unsigned)strxfrm(x, "6502", sizeof x), x,
         (unsigned)strxfrm(NULL, "longer string", 0));
  return 0;
}
