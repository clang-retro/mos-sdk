// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <fenv.h> for the 6502 (ISO C11 7.6).
//
// The compiler does floating-point arithmetic in software. The arithmetic
// rounds to nearest and raises no exceptions. Thus FE_TONEAREST is the only
// rounding mode, and no exception macros (FE_INEXACT and the others) are
// defined. FE_ALL_EXCEPT is 0.

#ifndef _FENV_H_
#define _FENV_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char fenv_t;
typedef unsigned char fexcept_t;

#define FE_ALL_EXCEPT 0
#define FE_TONEAREST 0

extern const fenv_t __fe_dfl_env;
#define FE_DFL_ENV (&__fe_dfl_env)

int feclearexcept(int excepts);
int fegetexceptflag(fexcept_t *flagp, int excepts);
int feraiseexcept(int excepts);
int fesetexceptflag(const fexcept_t *flagp, int excepts);
int fetestexcept(int excepts);
int fegetround(void);
int fesetround(int round);
int fegetenv(fenv_t *envp);
int feholdexcept(fenv_t *envp);
int fesetenv(const fenv_t *envp);
int feupdateenv(const fenv_t *envp);

#ifdef __cplusplus
}
#endif

#endif // not _FENV_H_
