/*
 * Open System Card for the PC Engine CD-ROM²: boot a disc.
 *
 * Licensed under the Apache License, Version 2.0 with LLVM Exceptions,
 * See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
 * information.
 */

#include "card.h"

/* Colors of the empty screen while the card boots (VCE format GGGRRRBBB). */
#define COLOR_WAIT 0x0003      /* Blue: no disc, or the disc is not ready. */
#define COLOR_NO_DATA 0x0038   /* Red: the disc has no data track. */
#define COLOR_NOT_BOOT 0x003B  /* Magenta: the data track has no boot data. */
#define COLOR_READ_ERROR 0x01F8 /* Yellow: a read failed. */

/* The boot information in the second sector of the data track. */
typedef struct {
  uint8_t sector_hi, sector_md, sector_lo; /* Program sectors, from here. */
  uint8_t sector_count;                    /* 0: no program sectors. */
  uint16_t load_address;
  uint16_t start_address;
  uint8_t mpr[5];     /* Banks for MPR 2 to 6, less $80. */
  uint8_t open_mode;  /* Not used by this card. */
  uint8_t unused[18];
  char system[24];    /* The name of the system, then a zero byte. */
} boot_info;

/* The name that a bootable disc has at offset 0x20 of its boot sector. */
static const char boot_system[] = "PC Engine CD-ROM SYSTEM";

/**
 * Show an error color and stop.
 *
 * @param color The color.
 */
__attribute__((noreturn)) static void fail(uint16_t color) {
  set_backdrop(color);
  for (;;)
    ;
}

/**
 * Find the first data track of the disc.
 *
 * @param lba Gets the logical block address of the start of the track.
 * @return true if the disc has a data track.
 */
static bool find_data_track(uint32_t *lba) {
  static const uint8_t cmd[10] = {0xDE, 0x00, 0, 0, 0, 0, 0, 0, 0, 0};
  uint8_t tracks[2];
  if (cd_command_in(cmd, tracks, sizeof(tracks)) != CD_OK)
    return false;
  uint8_t last = bcd_to_bin(tracks[1]);
  for (uint8_t track = bcd_to_bin(tracks[0]); track <= last; track++) {
    uint8_t control;
    /* The track number goes to the CD unit in BCD. */
    uint8_t bcd = ((track / 10) << 4) | (track % 10);
    if (cd_track_info(bcd, lba, &control) == CD_OK && (control & 0x04))
      return true;
  }
  return false;
}

/**
 * Boot the disc: find its data track, read the boot information, load the
 * program and start it. Called by the reset code.
 */
__attribute__((noreturn)) void __card_boot(void) {
  card_vdc_init();
  set_backdrop(COLOR_WAIT);

  /* Wait for a disc. */
  cd_hw_reset();
  while (cd_test_unit_ready() != CD_OK)
    ;

  uint32_t base;
  if (!find_data_track(&base))
    fail(COLOR_NO_DATA);

  /* The first two sectors of the data track hold the boot information. */
  cd_sink sink = {SINK_MEMORY, 0, 0, BOOT_SECTORS, 0};
  if (cd_read_sectors(base, 2, &sink) != CD_OK)
    fail(COLOR_READ_ERROR);

  const boot_info *info = (const boot_info *)BOOT_INFO;
  for (uint8_t i = 0; i < sizeof(boot_system); i++)
    if (info->system[i] != boot_system[i])
      fail(COLOR_NOT_BOOT);

  /* All later sector numbers are from the start of the data track. */
  card_set_base(base);

  for (uint8_t i = 0; i < 5; i++)
    set_mpr(i + 2, 0x80 + info->mpr[i]);

  if (info->sector_count) {
    uint32_t first = base + (((uint32_t)info->sector_hi << 16) |
                             ((uint16_t)info->sector_md << 8) |
                             info->sector_lo);
    cd_sink program = {SINK_MEMORY, 0, 0, info->load_address, 0};
    if (cd_read_sectors(first, info->sector_count, &program) != CD_OK)
      fail(COLOR_READ_ERROR);
  }

  /* Start the program with the vertical blank interrupt on, so that the
   * frame counter, the joypads and ex_vsync work. */
  set_backdrop(0);
  REG16(BIOS_CR_LO) = 0x0008;
  REG8(BIOS_VDC_REG) = 5;
  REG8(0x0000) = 5;
  REG16(0x0002) = 0x0008;
  REG8(0x1402) = 0x05; /* Only the VDC interrupt. */
  REG16(CARD_JUMP) = info->start_address;
  __card_start_program();
}
