#ifndef _NEO6502_TIME_H_
#define _NEO6502_TIME_H_

// clock() returns the 100 Hz system timer.
#define CLOCKS_PER_SEC ((clock_t)100)

#include_next <time.h>

#endif // not _NEO6502_TIME_H_
