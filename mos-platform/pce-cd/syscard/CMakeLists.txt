# Open System Card: a HuCard image that boots pce-cd discs in emulators,
# so that the SDK can test CD programs without a System Card ROM.
cmake_minimum_required(VERSION 3.18)
project(pce-cd-syscard LANGUAGES C ASM)

add_executable(opencard.pce entry.S cdrom.c bios.c boot.c)
target_include_directories(opencard.pce PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# The card must fit in one 8 KiB bank, so optimize for size. It keeps no
# data in zero page, because the zero page belongs to the CD program.
target_compile_options(opencard.pce PRIVATE -Oz -mlto-zp=0)
target_link_options(opencard.pce PRIVATE -Oz -mlto-zp=0 -nostartfiles
  -L${CMAKE_CURRENT_SOURCE_DIR} -T${CMAKE_CURRENT_SOURCE_DIR}/syscard.ld)
set_property(TARGET opencard.pce APPEND PROPERTY LINK_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/syscard.ld)
install(TARGETS opencard.pce DESTINATION share/pce-cd)
