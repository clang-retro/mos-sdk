# Each example is a CD image: NAME.iso and NAME.cue, made by pce-mkcd after
# the link. The ELF file is NAME.iso.elf.
function(add_cd_example name)
  add_executable(${name} ${name}.c)
  set_target_properties(${name} PROPERTIES SUFFIX .iso)
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/${name}.iso
    ${CMAKE_CURRENT_BINARY_DIR}/${name}.cue
    ${CMAKE_CURRENT_BINARY_DIR}/${name}.iso.elf
    TYPE BIN)
endfunction()

add_cd_example(vsync-colors)
add_cd_example(cd-player)
