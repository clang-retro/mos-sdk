// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <time.h> (ISO C11 7.27) for all platforms.
//
// The functions use UTC: there are no time zones and no daylight saving
// time, so localtime is gmtime. clock, time and timespec_get need a clock
// of the platform. Here they report that no clock is available; a platform
// with a clock (for example the Picocomputer 6502) defines its own. All
// functions are weak, so that a platform can replace each of them.

#include <errno.h>
#include <limits.h>
#include <string.h>
#include <time.h>

#define SECS_PER_DAY 86400L

/// Return the number of days from 1970-01-01 to the date Y-M-D of the
/// proleptic Gregorian calendar (M is 1 to 12).
static long days_from_civil(long y, int m, int d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const long yoe = y - era * 400;
  const long doy = (153L * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

/// Return true if Y is a leap year.
static int is_leap(long y) {
  return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

/// Store the UTC time T in *TM. Return TM, or NULL if the year does not
/// fit in tm_year.
static struct tm *to_tm(time_t t, struct tm *tm) {
  long days = (long)(t / SECS_PER_DAY);
  long secs = (long)(t % SECS_PER_DAY);
  if (secs < 0) {
    secs += SECS_PER_DAY;
    --days;
  }
  // The civil date of days (the inverse of days_from_civil).
  const long z = days + 719468;
  const long era = (z >= 0 ? z : z - 146096) / 146097;
  const long doe = z - era * 146097;
  const long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const long mp = (5 * doy + 2) / 153;
  const int mon = (int)(mp < 10 ? mp + 3 : mp - 9);
  const long year = yoe + era * 400 + (mon <= 2);
  if (year - 1900 > INT_MAX || year - 1900 < INT_MIN) {
    errno = EOVERFLOW;
    return NULL;
  }
  tm->tm_year = (int)(year - 1900);
  tm->tm_mon = mon - 1;
  tm->tm_mday = (int)(doy - (153 * mp + 2) / 5 + 1);
  tm->tm_hour = (int)(secs / 3600);
  tm->tm_min = (int)(secs / 60 % 60);
  tm->tm_sec = (int)(secs % 60);
  tm->tm_yday = (int)(days - days_from_civil(year, 1, 1));
  tm->tm_wday = (int)((days % 7 + 11) % 7); // 1970-01-01 is a Thursday.
  tm->tm_isdst = 0;
  return tm;
}

/// Return the processor time. No clock: return -1.
__attribute__((weak)) clock_t clock(void) { return (clock_t)-1; }

/// Return the calendar time, and store it in *TIMER. No clock: -1.
__attribute__((weak)) time_t time(time_t *timer) {
  if (timer)
    *timer = (time_t)-1;
  return (time_t)-1;
}

/// Store the time of BASE in *TS. Return BASE, or 0 if the platform has no
/// such clock. TIME_UTC uses time(). TIME_MONOTONIC uses clock().
__attribute__((weak)) int timespec_get(struct timespec *ts, int base) {
  if (base == TIME_MONOTONIC) {
    const clock_t c = clock();
    if (c == (clock_t)-1)
      return 0;
    ts->tv_sec = c / CLOCKS_PER_SEC;
    ts->tv_nsec =
        (long)((long long)(c % CLOCKS_PER_SEC) * 1000000000 / CLOCKS_PER_SEC);
    return base;
  }
  const time_t t = time(NULL);
  if (base != TIME_UTC || t == (time_t)-1)
    return 0;
  ts->tv_sec = t;
  ts->tv_nsec = 0;
  return base;
}

/// Return TIME1 - TIME0 in seconds.
__attribute__((weak)) double difftime(time_t time1, time_t time0) {
  return (double)(time1 - time0);
}

/// Normalize *TIMEPTR and return its UTC calendar time.
__attribute__((weak)) time_t mktime(struct tm *timeptr) {
  // Normalize the month first: it selects the year.
  long year = 1900L + timeptr->tm_year + timeptr->tm_mon / 12;
  int mon = timeptr->tm_mon % 12;
  if (mon < 0) {
    mon += 12;
    --year;
  }
  // The other fields can be out of their ranges: they add to the time.
  const time_t t =
      (time_t)(days_from_civil(year, mon + 1, 1) + timeptr->tm_mday - 1) *
          SECS_PER_DAY +
      (time_t)timeptr->tm_hour * 3600 + (time_t)timeptr->tm_min * 60 +
      timeptr->tm_sec;
  struct tm tm;
  if (!to_tm(t, &tm))
    return (time_t)-1;
  *timeptr = tm;
  return t;
}

/// Return the broken-down UTC time of *TIMER.
__attribute__((weak)) struct tm *gmtime(const time_t *timer) {
  static struct tm tm;
  return to_tm(*timer, &tm);
}

/// Return the broken-down local time of *TIMER, which is UTC.
__attribute__((weak)) struct tm *localtime(const time_t *timer) {
  /// Return the broken-down UTC time of *TIMER.
  return gmtime(timer);
}

/// Return *TIMEPTR as text, for example "Sun Sep 16 01:03:52 1973\n".
__attribute__((weak)) char *asctime(const struct tm *timeptr) {
  // "Sun Sep 16 01:03:52 1973\n" and a null character.
  static char buf[26 + 8];
  /// Write TIMEPTR to S as FORMAT says, at most MAXSIZE characters.
  strftime(buf, sizeof buf, "%a %b %e %H:%M:%S %Y\n", timeptr);
  return buf;
}

/// Return the local time *TIMER as text, like asctime.
__attribute__((weak)) char *ctime(const time_t *timer) {
  const struct tm *tm = localtime(timer);
  return tm ? asctime(tm) : NULL;
}

// strftime

static const char day_names[7][10] = {"Sunday",    "Monday",   "Tuesday",
                                      "Wednesday", "Thursday", "Friday",
                                      "Saturday"};
static const char month_names[12][10] = {
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"};

/// The output of strftime: the buffer, its size and the length so far.
struct out {
  char *s;
  size_t max;
  size_t len;
};

/// Append the N characters at P to O.
static void put(struct out *o, const char *p, size_t n) {
  for (; n; --n, ++p, ++o->len)
    if (o->len < o->max)
      o->s[o->len] = *p;
}

/// Append the decimal number V to O, with at least WIDTH digits. PAD is
/// '0' or ' '.
static void put_num(struct out *o, long v, int width, char pad) {
  char buf[12];
  int i = sizeof buf;
  const int neg = v < 0;
  unsigned long u = neg ? 0UL - (unsigned long)v : (unsigned long)v;
  do {
    buf[--i] = (char)('0' + u % 10);
    u /= 10;
  } while (u);
  while ((int)sizeof buf - i < width - neg)
    buf[--i] = pad;
  if (neg)
    buf[--i] = '-';
  put(o, buf + i, sizeof buf - i);
}

/// Return the number of ISO 8601 weeks in the year that has the day of
/// year YDAY on the weekday WDAY (Sunday is 0).
static int iso_weeks(long year, int yday, int wday) {
  const int jan1 = ((wday - yday) % 7 + 7) % 7;
  return jan1 == 4 || (jan1 == 3 && is_leap(year)) ? 53 : 52;
}

/// Return the ISO 8601 week of TM and store its week-based year in *YEAR.
static int iso_week(const struct tm *tm, long *year) {
  const long y = 1900L + tm->tm_year;
  const int wd = (tm->tm_wday + 6) % 7; // Monday is 0.
  int w = (tm->tm_yday - wd + 10) / 7;
  *year = y;
  if (w < 1) { // The last week of the year before.
    const int prev_len = 365 + is_leap(y - 1);
    *year = y - 1;
    return iso_weeks(y - 1, tm->tm_yday + prev_len, tm->tm_wday);
  }
  if (w > iso_weeks(y, tm->tm_yday, tm->tm_wday)) {
    *year = y + 1;
    w = 1;
  }
  return w;
}

/// Append the conversion C of TM to O.
static void convert(struct out *o, char c, const struct tm *tm) {
  const long year = 1900L + tm->tm_year;
  long iso_year;
  const char *str;
  switch (c) {
  case 'a':
    put(o, day_names[tm->tm_wday % 7], 3);
    return;
  case 'A':
    str = day_names[tm->tm_wday % 7];
    put(o, str, strlen(str));
    return;
  case 'b':
  case 'h':
    put(o, month_names[tm->tm_mon % 12], 3);
    return;
  case 'B':
    str = month_names[tm->tm_mon % 12];
    put(o, str, strlen(str));
    return;
  case 'c':
    str = "%a %b %e %H:%M:%S %Y";
    break;
  case 'C':
    put_num(o, year / 100, 2, '0');
    return;
  case 'd':
    put_num(o, tm->tm_mday, 2, '0');
    return;
  case 'D':
  case 'x':
    str = "%m/%d/%y";
    break;
  case 'e':
    put_num(o, tm->tm_mday, 2, ' ');
    return;
  case 'F':
    str = "%Y-%m-%d";
    break;
  case 'g':
    iso_week(tm, &iso_year);
    put_num(o, (iso_year % 100 + 100) % 100, 2, '0');
    return;
  case 'G':
    iso_week(tm, &iso_year);
    put_num(o, iso_year, 1, '0');
    return;
  case 'H':
    put_num(o, tm->tm_hour, 2, '0');
    return;
  case 'I':
    put_num(o, (tm->tm_hour + 11) % 12 + 1, 2, '0');
    return;
  case 'j':
    put_num(o, tm->tm_yday + 1, 3, '0');
    return;
  case 'm':
    put_num(o, tm->tm_mon + 1, 2, '0');
    return;
  case 'M':
    put_num(o, tm->tm_min, 2, '0');
    return;
  case 'n':
    put(o, "\n", 1);
    return;
  case 'p':
    put(o, tm->tm_hour < 12 ? "AM" : "PM", 2);
    return;
  case 'r':
    str = "%I:%M:%S %p";
    break;
  case 'R':
    str = "%H:%M";
    break;
  case 'S':
    put_num(o, tm->tm_sec, 2, '0');
    return;
  case 't':
    put(o, "\t", 1);
    return;
  case 'T':
  case 'X':
    str = "%H:%M:%S";
    break;
  case 'u':
    put_num(o, (tm->tm_wday + 6) % 7 + 1, 1, '0');
    return;
  case 'U':
    put_num(o, (tm->tm_yday + 7 - tm->tm_wday) / 7, 2, '0');
    return;
  case 'V':
    put_num(o, iso_week(tm, &iso_year), 2, '0');
    return;
  case 'w':
    put_num(o, tm->tm_wday, 1, '0');
    return;
  case 'W':
    put_num(o, (tm->tm_yday + 7 - (tm->tm_wday + 6) % 7) / 7, 2, '0');
    return;
  case 'y':
    put_num(o, (year % 100 + 100) % 100, 2, '0');
    return;
  case 'Y':
    put_num(o, year, 1, '0');
    return;
  case 'z': // UTC.
    if (tm->tm_isdst >= 0)
      put(o, "+0000", 5);
    return;
  case 'Z':
    if (tm->tm_isdst >= 0)
      put(o, "UTC", 3);
    return;
  case '%':
    put(o, "%", 1);
    return;
  default: // Not a conversion: copy it.
    put(o, "%", 1);
    put(o, &c, 1);
    return;
  }
  // A conversion that is a sequence of other conversions.
  for (; *str; ++str) {
    if (*str == '%')
      convert(o, *++str, tm);
    else
      put(o, str, 1);
  }
}

/// Write TIMEPTR to S as FORMAT says, at most MAXSIZE characters.
__attribute__((weak)) size_t strftime(char *__restrict__ s, size_t maxsize,
                                      const char *__restrict__ format,
                                      const struct tm *__restrict__ timeptr) {
  struct out o = {s, maxsize, 0};
  for (; *format; ++format) {
    if (*format != '%') {
      put(&o, format, 1);
      continue;
    }
    if (!*++format)
      break;
    if (*format == 'E' || *format == 'O') { // Modifiers of other locales.
      if (!*++format)
        break;
    }
    convert(&o, *format, timeptr);
  }
  if (o.len >= maxsize)
    return 0;
  s[o.len] = '\0';
  return o.len;
}
