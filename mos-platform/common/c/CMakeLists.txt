# The math.h functions from the fdlibm sources of picolibc.
set(MATH_FDLIBM_SOURCES
  math/k_cos.c
  math/k_rem_pio2.c
  math/k_sin.c
  math/k_tan.c
  math/kf_cos.c
  math/kf_sin.c
  math/kf_tan.c
  math/s_acos.c
  math/s_acosh.c
  math/s_asin.c
  math/s_asinh.c
  math/s_atan.c
  math/s_atan2.c
  math/s_atanh.c
  math/s_cbrt.c
  math/s_cos.c
  math/s_cosh.c
  math/s_erf.c
  math/s_exp.c
  math/s_exp10.c
  math/s_exp2.c
  math/s_expm1.c
  math/s_fmod.c
  math/s_hypot.c
  math/s_log.c
  math/s_log10.c
  math/s_log1p.c
  math/s_log2.c
  math/s_pow.c
  math/s_rem_pio2.c
  math/s_remainder.c
  math/s_remquo.c
  math/s_sin.c
  math/s_sinh.c
  math/s_sqrt.c
  math/s_tan.c
  math/s_tanh.c
  math/s_tgamma.c
  math/sf_acos.c
  math/sf_acosh.c
  math/sf_asin.c
  math/sf_asinh.c
  math/sf_atan.c
  math/sf_atan2.c
  math/sf_atanh.c
  math/sf_cbrt.c
  math/sf_cos.c
  math/sf_cosh.c
  math/sf_erf.c
  math/sf_exp.c
  math/sf_exp10.c
  math/sf_exp2.c
  math/sf_expm1.c
  math/sf_fmod.c
  math/sf_hypot.c
  math/sf_lgamma.c
  math/sf_log.c
  math/sf_log10.c
  math/sf_log1p.c
  math/sf_log2.c
  math/sf_pow.c
  math/sf_remainder.c
  math/sf_remquo.c
  math/sf_sin.c
  math/sf_sinh.c
  math/sf_sqrt.c
  math/sf_tan.c
  math/sf_tanh.c
  math/sf_tgamma.c
  math/sr_lgamma.c
  math/srf_lgamma.c
)

# C standard library and C++ abi.
add_platform_library(common-c
  # assert.h
  assert.c

  # ctype.h
  ctype.c

  # errno.h
  errno.c

  # fenv.h
  fenv.c

  # inttypes.h
  inttypes.c

  # locale.h
  locale.c

  # math.h
  ${MATH_FDLIBM_SOURCES}
  math/math.cc

  # setjmp.h
  setjmp.S

  # signal.h
  signal.c
  signal-handlers.c

  # stdio.h
  char-conv.c
  printf.cc
  stdio-minimal.c
  wstdio.c
  stdio-full.c
  remove.s
  rename.s

  # stdlib.h
  abs.cc
  atoi.cc
  bsearch.c
  div.cc
  stdlib.cc
  strtod.cc
  malloc.cc
  malloc.s
  qsort.c
  quick-exit.cc
  scanf.cc

  # sys/random.h
  getentropy.c

  # time.h
  time.c

  # string.h
  mem.c
  strerror.c
  string.c

  # wchar.h, wctype.h, uchar.h
  wchar.c
  wctype.c

  # __cxa_atexit, which C programs use too. The rest of the C++ ABI is
  # libc++abi (built by build-libcxx.cmake).
  atexit-impl.cc
  cxa-atexit.cc

  # Internal libraries
  util.c
  varint.cc

  # cc65 low level I/O
  _directerrno.s
  _mappederrno.s
  _oserror.s
  _seterrno.s
)
# Prevent the implementation of libcalls from being reduced to a call of those libcalls.
set_property(SOURCE mem.c PROPERTY COMPILE_OPTIONS -fno-builtin-memset)
# The fdlibm sources include fdlibm.h from their own directory.
set_property(SOURCE ${MATH_FDLIBM_SOURCES}
  APPEND PROPERTY INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/math)
target_include_directories(common-c SYSTEM BEFORE PUBLIC ${INCLUDE_DIR})
# The C++ sources of the C library use small internal C++ headers, not libc++.
target_include_directories(common-c BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cxx)
target_link_libraries(common-c PRIVATE common-asminc)

add_platform_library(common-printf_flt printf.cc)
target_include_directories(common-printf_flt SYSTEM BEFORE PUBLIC ${INCLUDE_DIR})
target_include_directories(common-printf_flt BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cxx)
set_property(TARGET common-printf_flt PROPERTY COMPILE_DEFINITIONS
  _PRINTF_FLOAT
)
