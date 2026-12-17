// Copyright 2022 LLVM-MOS Project
// Licensed under the Apache License, Version 2.0 with LLVM Exceptions.
// See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
// information.

// Originally from the Public Domain C library (PDCLib).

#ifdef __cplusplus
extern "C" {
#endif

#include <__internal.h>

#ifndef _ASSERT_H
#define _ASSERT_H
void __assert(const char *file, const char *line, const char *function,
              const char *expr);
#endif

/* If NDEBUG is set, assert() is a null operation. */
#undef assert

#ifdef NDEBUG
#define assert(ignore) ((void)0)
#else
// Breaking this apart by component saves space.
#define assert(expression)                                                     \
  ((expression) ? (void)0                                                      \
                : __assert(__FILE__, _VALUE_TO_STRING(__LINE__), __func__,     \
                           #expression))
#endif

// C11 7.2: static_assert expands to _Static_assert. C++ has its own
// keyword, and C23 makes static_assert a keyword.
#if !defined(__cplusplus) &&                                                   \
    (!defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L)
#undef static_assert
#define static_assert _Static_assert
#endif

#ifdef __cplusplus
}
#endif
