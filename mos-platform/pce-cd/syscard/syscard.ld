/* Open System Card: one 8 KiB bank at $E000 with the code, and 248 KiB of
 * padding with the version markers, for a 256 KiB HuCard image. */

INCLUDE pce-imag-regs.ld

MEMORY {
  rom_bank0 : ORIGIN = 0xe000, LENGTH = 0x2000
  /* The rest of the image. Address 0x10000 is offset 0x2000 in the file. */
  rom_rest : ORIGIN = 0x10000, LENGTH = 0x3e000
  zp : ORIGIN = __rc31 + 1, LENGTH = 0
  ram (rw) : ORIGIN = 0xf82273, LENGTH = 0x22d0 - 0x2273
}

REGION_ALIAS("c_readonly", rom_bank0)
REGION_ALIAS("c_writeable", ram)

SECTIONS {
  .bios_table 0xe000 : { KEEP(*(.bios_table)) } >rom_bank0
  INCLUDE text.ld
  INCLUDE rodata.ld
  INCLUDE data.ld
  INCLUDE zp.ld
  INCLUDE bss.ld
  INCLUDE noinit.ld
  .vectors 0xfff6 : { KEEP(*(.vectors)) } >rom_bank0

  .marker_version 0x10000 + 0x29c4 - 0x2000 : { KEEP(*(.marker_version)) } >rom_rest
  .marker_system 0x10000 + 0x3ffb6 - 0x2000 : { KEEP(*(.marker_system)) } >rom_rest
}

/* The card has no copy loop for initialized data: keep all of it const. */
ASSERT(SIZEOF(.data) == 0, "The card cannot have initialized data in RAM.")
ASSERT(__bios_table == 0xe000, "The jump table must be at $E000.")

OUTPUT_FORMAT { FULL(rom_bank0) FULL(rom_rest) }
