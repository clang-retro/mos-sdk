#include <inttypes.h>

#include <stdlib.h>
#include <wchar.h>

intmax_t imaxabs(intmax_t j) { return __builtin_llabs(j); }

imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom) {
  lldiv_t llr = lldiv(numer, denom);
  imaxdiv_t r = {llr.quot, llr.rem};
  return r;
}

__attribute__((weak)) intmax_t strtoimax(const char *__restrict__ nptr,
                                         char **__restrict__ endptr, int base) {
  return strtoll(nptr, endptr, base);
}

__attribute__((weak)) uintmax_t
strtoumax(const char *__restrict__ nptr, char **__restrict__ endptr, int base) {
  return strtoull(nptr, endptr, base);
}

/// Convert the initial part of the wide string NPTR to intmax_t. Refer to
/// strtoimax.
__attribute__((weak)) intmax_t wcstoimax(const wchar_t *__restrict__ nptr,
                                         wchar_t **__restrict__ endptr,
                                         int base) {
  return wcstoll(nptr, endptr, base);
}

/// Convert the initial part of the wide string NPTR to uintmax_t. Refer to
/// strtoumax.
__attribute__((weak)) uintmax_t wcstoumax(const wchar_t *__restrict__ nptr,
                                          wchar_t **__restrict__ endptr,
                                          int base) {
  return wcstoull(nptr, endptr, base);
}
