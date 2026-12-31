platform(pce-cd COMPLETE PARENT pce-common)

if(NOT CMAKE_CROSSCOMPILING)
  # The open System Card is a program for the pce platform. Build it with
  # the SDK that mos-platform installs, as the examples are built.
  ExternalProject_Get_Property(mos-platform INSTALL_DIR)
  get_filename_component(llvm_mos ${LLVM_MOS_C_COMPILER} DIRECTORY)
  ExternalProject_Add(pce-cd-syscard
    SOURCE_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/syscard
    INSTALL_DIR  ${CMAKE_BINARY_DIR}/pce-cd-syscard
    BINARY_DIR   ${CMAKE_BINARY_DIR}/pce-cd-syscard/build
    STAMP_DIR    ${CMAKE_BINARY_DIR}/pce-cd-syscard/build/stamp
    TMP_DIR      ${CMAKE_BINARY_DIR}/pce-cd-syscard/build/tmp
    DOWNLOAD_DIR ${CMAKE_BINARY_DIR}/pce-cd-syscard/build
    CMAKE_ARGS
      -DCMAKE_BUILD_TYPE=MinSizeRel
      -DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
      -DLLVM_MOS=${llvm_mos}
      "-DCMAKE_C_FLAGS=--config ${INSTALL_DIR}/bin/mos-pce.cfg"
      "-DCMAKE_ASM_FLAGS=--config ${INSTALL_DIR}/bin/mos-pce.cfg"
      -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/cmake/llvm-mos-toolchain.cmake
    BUILD_ALWAYS On
    DEPENDS mos-platform)
  ExternalProject_Get_Property(pce-cd-syscard INSTALL_DIR)
  install(DIRECTORY ${INSTALL_DIR}/share/ DESTINATION share)
  return()
endif()

install(FILES
  binary-cd.ld
  binary-scd.ld
  ipl.ld
  ipl-ram.ld
  cd-memory.ld
  cd-sections.ld
  cd-ram-banked-sections.ld
  ipl-cd-ram-banked-sections.ld
  scd-ram-banked-sections.ld
  cd-boot.ld
TYPE LIB)

include_directories(BEFORE SYSTEM .)

# crt0 build code

add_platform_library(pce-cd-crt0
  crt0/copy-zp-data.S
  crt0/zero-bss.S
  crt0/zero-zp-bss.S
)
merge_libraries(pce-cd-crt0
  common-init-stack
  common-exit-loop
)

target_link_libraries(pce-cd-crt0 PRIVATE common-asminc)
target_compile_options(pce-cd-crt0 PUBLIC -mcpu=moshuc6280)

# libpce extensions build code

add_platform_library(pce-cd-c
  libpce/src/cd/bios.c
)

target_include_directories(pce-cd-c SYSTEM BEFORE PUBLIC libpce/include)
target_include_directories(pce-cd-c SYSTEM BEFORE PUBLIC ../pce-common/libpce/include)
target_compile_options(pce-cd-c PUBLIC -mcpu=moshuc6280)
target_link_libraries(pce-cd-c PRIVATE common-asminc)

install(DIRECTORY libpce/include/pce TYPE INCLUDE)
install(FILES libpce/include/pce-cd.h TYPE INCLUDE)
