# Build libc++ and libc++abi for the 6502 from an LLVM source tree, and
# install them into the common platform of the SDK:
#
#   mos-platform/common/include/c++/v1   the libc++ headers
#   mos-platform/common/lib/libc++.a     libc++
#   mos-platform/common/lib/libc++abi.a  libc++abi (the C++ ABI: new and
#                                        delete, RTTI, guards, terminate)
#
# The libraries have no exceptions, threads, locales, file system, random
# device or time zone database. Unicode is off: std::format counts a byte as
# one column. Refer to docs/cxx.md.
#
# mos_add_libcxx(MOS_PLATFORM_INSTALL_DIR) adds the mos-libcxx target. It
# runs after mos-platform, because it compiles with the common platform's
# clang configuration and C headers.

set(LLVM_MOS_LIBCXX_SOURCE "" CACHE PATH
  "LLVM source tree (with runtimes, libcxx and libcxxabi) to build libc++ from")

# Adds the mos-libcxx target, which builds libc++ and libc++abi with the
# common platform in INSTALL_DIR and installs them there.
function(mos_add_libcxx install_dir)
  if(NOT LLVM_MOS_LIBCXX_SOURCE)
    message(FATAL_ERROR "Set LLVM_MOS_LIBCXX_SOURCE to an LLVM source tree: "
      "the SDK builds libc++ from its runtimes directory.")
  endif()
  if(NOT EXISTS ${LLVM_MOS_LIBCXX_SOURCE}/runtimes/CMakeLists.txt)
    message(FATAL_ERROR "${LLVM_MOS_LIBCXX_SOURCE} has no runtimes directory.")
  endif()

  # CMake identifies the compiler from an object file, which -flto makes a
  # bitcode file. Thus the flags turn LTO off for CMake's checks, and the
  # libraries' own compile flags turn it on again: the libraries are bitcode,
  # as the C library is.
  set(flags "--config ${install_dir}/bin/mos-common.cfg ${LLVM_MOS_ARCH_FLAGS} -fno-lto -fno-exceptions")
  get_filename_component(compiler_dir ${LLVM_MOS_CXX_COMPILER} DIRECTORY)

  ExternalProject_Add(mos-libcxx
    SOURCE_DIR   ${LLVM_MOS_LIBCXX_SOURCE}/runtimes
    BINARY_DIR   libcxx
    STAMP_DIR    libcxx/stamp
    TMP_DIR      libcxx/tmp
    DOWNLOAD_DIR libcxx
    CMAKE_ARGS
      -DCMAKE_BUILD_TYPE=MinSizeRel
      -DCMAKE_SYSTEM_NAME=Generic
      -DCMAKE_INSTALL_PREFIX=${install_dir}/mos-platform/common
      -DCMAKE_C_COMPILER=${LLVM_MOS_C_COMPILER}
      -DCMAKE_CXX_COMPILER=${LLVM_MOS_CXX_COMPILER}
      -DCMAKE_ASM_COMPILER=${LLVM_MOS_ASM_COMPILER}
      -DCMAKE_C_FLAGS=${flags}
      -DCMAKE_CXX_FLAGS=${flags}
      -DCMAKE_AR=${compiler_dir}/llvm-ar
      -DCMAKE_RANLIB=${compiler_dir}/llvm-ranlib
      -DCMAKE_NM=${compiler_dir}/llvm-nm
      -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
      # The checks for libraries link nothing (the common platform has no
      # linker script), so they all pass. There are no such libraries.
      -DLIBCXX_HAS_PTHREAD_LIB=NO
      -DLIBCXX_HAS_RT_LIB=NO
      -DLIBCXX_HAS_ATOMIC_LIB=NO
      -DLIBCXX_HAS_GCC_LIB=NO
      -DLIBCXX_HAS_GCC_S_LIB=NO
      -DLIBCXXABI_HAS_DL_LIB=NO
      -DLIBCXXABI_HAS_PTHREAD_LIB=NO
      -DLIBCXXABI_HAS_GCC_LIB=NO
      -DLIBCXXABI_HAS_GCC_S_LIB=NO
      -DLIBCXXABI_HAS_CXA_THREAD_ATEXIT_IMPL=NO
      -DLLVM_ENABLE_RUNTIMES=libcxx$<SEMICOLON>libcxxabi
      -DLLVM_INCLUDE_TESTS=OFF
      -DLIBCXX_ADDITIONAL_COMPILE_FLAGS=-flto
      -DLIBCXXABI_ADDITIONAL_COMPILE_FLAGS=-flto
      -DLIBCXX_CXX_ABI=libcxxabi
      # std::deque allocates blocks of 512 bytes, not 4 KiB: the default heap
      # of the SDK is 4 KiB.
      -DLIBCXX_ABI_DEFINES=_LIBCPP_ABI_USE_SMALL_DEQUE_BLOCK_SIZE
      -DLIBCXX_ENABLE_SHARED=OFF
      -DLIBCXX_ENABLE_EXCEPTIONS=OFF
      -DLIBCXX_ENABLE_RTTI=ON
      -DLIBCXX_ENABLE_THREADS=OFF
      -DLIBCXX_ENABLE_MONOTONIC_CLOCK=ON
      -DLIBCXX_ENABLE_LOCALIZATION=OFF
      -DLIBCXX_ENABLE_UNICODE=OFF
      -DLIBCXX_ENABLE_WIDE_CHARACTERS=ON
      -DLIBCXX_ENABLE_FILESYSTEM=OFF
      -DLIBCXX_ENABLE_RANDOM_DEVICE=ON
      -DLIBCXX_ENABLE_TIME_ZONE_DATABASE=OFF
      -DLIBCXX_INSTALL_MODULES=OFF
      -DLIBCXX_INCLUDE_BENCHMARKS=OFF
      -DLIBCXX_INCLUDE_TESTS=OFF
      -DLIBCXX_USE_COMPILER_RT=ON
      -DLIBCXXABI_ENABLE_SHARED=OFF
      -DLIBCXXABI_ENABLE_EXCEPTIONS=OFF
      -DLIBCXXABI_ENABLE_THREADS=OFF
      -DLIBCXXABI_BAREMETAL=ON
      -DLIBCXXABI_NON_DEMANGLING_TERMINATE=ON
      -DLIBCXXABI_USE_LLVM_UNWINDER=OFF
      -DLIBCXXABI_USE_COMPILER_RT=ON
      -DLIBCXXABI_INCLUDE_TESTS=OFF
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target cxx cxxabi
    INSTALL_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR>
      --target install-cxx install-cxxabi
    USES_TERMINAL_CONFIGURE On
    USES_TERMINAL_BUILD On
    USES_TERMINAL_INSTALL On
    BUILD_ALWAYS On
    DEPENDS mos-platform)
endfunction()
