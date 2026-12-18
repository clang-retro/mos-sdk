#ifndef _SIM_STDLIB_H_
#define _SIM_STDLIB_H_

#include_next <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

// The cycle counter of the simulator. The type agrees with clock in
// <time.h>, so a program can include both headers.
long clock(void);
void reset_clock();

#ifdef __cplusplus
}
#endif

#endif // not _SIM_STDLIB_H_
