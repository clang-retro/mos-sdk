# Put the tools in one directory, so that the examples can find the post-link
# tools (pce-mkcd, elftocpm65) before the SDK is installed.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/utils/bin)

add_subdirectory(elftocpm65)
add_subdirectory(ft2-nsf2data)
add_subdirectory(ft2-text2data)
add_subdirectory(pce-mkcd)
add_subdirectory(sim)
