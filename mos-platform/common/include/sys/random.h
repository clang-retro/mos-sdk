// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <sys/random.h> for the 6502: getentropy, as in POSIX.1-2024.

#ifndef _SYS_RANDOM_H_
#define _SYS_RANDOM_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GETENTROPY_MAX 256

// Fill BUFFER with LENGTH random bytes. Return 0, or -1 and set errno.
int getentropy(void *buffer, size_t length);

#ifdef __cplusplus
}
#endif

#endif // not _SYS_RANDOM_H_
