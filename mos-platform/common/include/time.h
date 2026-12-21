// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <time.h> for the 6502 (ISO C11 7.27). The times are UTC. A platform
// without a clock returns -1 from clock and time.

#ifndef _TIME_H_
#define _TIME_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// The units of clock(). A platform with a clock defines its own value.
#ifndef CLOCKS_PER_SEC
#define CLOCKS_PER_SEC ((clock_t)1000000)
#endif

#define TIME_UTC 1
// The timespec_get base for a clock that only goes forward (C23). It counts
// from an unspecified start, in the units of clock().
#define TIME_MONOTONIC 2

typedef long long time_t;
typedef long clock_t;

struct tm {
  int tm_sec;
  int tm_min;
  int tm_hour;
  int tm_mday;
  int tm_mon;
  int tm_year;
  int tm_wday;
  int tm_yday;
  int tm_isdst;
};

struct timespec {
  time_t tv_sec;
  long tv_nsec;
};

clock_t clock(void);
double difftime(time_t time1, time_t time0);
time_t time(time_t *timep);
time_t mktime(struct tm *timep);
int timespec_get(struct timespec *ts, int base);
struct tm *gmtime(const time_t *timep);
struct tm *localtime(const time_t *timep);
size_t strftime(char *__restrict__ s, size_t maxsize,
                const char *__restrict__ format,
                const struct tm *__restrict__ timep);
char *asctime(const struct tm *timep);
char *ctime(const time_t *timep);

#ifdef __cplusplus
}
#endif

#endif // not _TIME_H_
