// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// <fenv.h>: the floating-point environment of the software arithmetic.
// There are no exception flags and only the FE_TONEAREST mode. Each
// function succeeds (returns 0) when it is asked for nothing else.

#include <fenv.h>

const fenv_t __fe_dfl_env = 0;

/// Clear the exception flags EXCEPTS. There are no flags.
__attribute__((weak)) int feclearexcept(int excepts) {
  return excepts & ~FE_ALL_EXCEPT;
}

/// Store the state of the exception flags EXCEPTS in *FLAGP.
__attribute__((weak)) int fegetexceptflag(fexcept_t *flagp, int excepts) {
  *flagp = 0;
  return excepts & ~FE_ALL_EXCEPT;
}

/// Raise the exceptions EXCEPTS. There are no exceptions.
__attribute__((weak)) int feraiseexcept(int excepts) {
  return excepts & ~FE_ALL_EXCEPT;
}

/// Set the exception flags EXCEPTS from *FLAGP.
__attribute__((weak)) int fesetexceptflag(const fexcept_t *flagp, int excepts) {
  (void)flagp;
  return excepts & ~FE_ALL_EXCEPT;
}

/// Return the exception flags of EXCEPTS that are set: none.
__attribute__((weak)) int fetestexcept(int excepts) {
  (void)excepts;
  return 0;
}

/// Return the rounding mode: always FE_TONEAREST.
__attribute__((weak)) int fegetround(void) { return FE_TONEAREST; }

/// Set the rounding mode ROUND. Only FE_TONEAREST is available.
__attribute__((weak)) int fesetround(int round) {
  return round != FE_TONEAREST;
}

/// Store the floating-point environment in *ENVP.
__attribute__((weak)) int fegetenv(fenv_t *envp) {
  *envp = 0;
  return 0;
}

/// Store the environment in *ENVP and clear the flags.
__attribute__((weak)) int feholdexcept(fenv_t *envp) {
  *envp = 0;
  return 0;
}

/// Set the floating-point environment from *ENVP.
__attribute__((weak)) int fesetenv(const fenv_t *envp) {
  (void)envp;
  return 0;
}

/// Set the environment from *ENVP and raise the saved exceptions.
__attribute__((weak)) int feupdateenv(const fenv_t *envp) {
  (void)envp;
  return 0;
}
