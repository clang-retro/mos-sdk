/* A boot program: clang runs pce-mkcd after the link, and pce-mkcd makes a
 * disc image (.iso and .cue) from it. The ELF file goes to <output>.elf. */
__pce_cd_boot = 1;
OUTPUT_FORMAT { BYTE(0) }
