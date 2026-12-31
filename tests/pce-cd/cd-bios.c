/*
 * Test of the CD BIOS calls of the pce-cd target. Run it with
 * tests/pce-cd/run-tests.sh, which boots it in MAME.
 *
 * The test writes "TestPass" or "TestFail" to RAM at $3F00. On a failure,
 * the byte at $3F08 is the number of the first check that failed.
 */

#include <pce-cd.h>
#include <pce.h>
#include <string.h>

#define RESULT ((volatile char *)0x3F00)
#define BUFFER ((uint8_t *)0x3000)

/* The program starts at sector 2 of the data track, and its first bytes
 * are the startup code at $4000. */
#define PROGRAM ((const uint8_t *)0x4000)

static uint8_t check_number;
static volatile uint8_t vsync_hook_count;

/**
 * Record the result of one check. Stop at the first failure.
 *
 * @param ok true if the check passed.
 */
static void check(bool ok) {
  check_number++;
  if (!ok) {
    RESULT[8] = check_number;
    memcpy((char *)RESULT, "TestFail", 8);
    for (;;)
      ;
  }
}

/** A sector number from a 24-bit value. */
static pce_sector_t sector(uint32_t value) {
  pce_sector_t s;
  s.hi = value >> 16;
  s.md = value >> 8;
  s.lo = value;
  return s;
}

/* The vertical blank hook. The card calls it with JSR from its interrupt
 * code, so it must keep all registers and end with RTS. */
asm(".text\n"
    ".global vsync_hook\n"
    "vsync_hook:\n"
    "  inc vsync_hook_count\n"
    "  rts\n");
void vsync_hook(void);

int main(void) {
  /* 1: the card says it is version 3.00. */
  check(pce_cdb_version() == 0x0300);

  /* 2-3: the disc has one track, and it is a data track. */
  pce_cdb_toc_data_t toc;
  check(pce_cdb_cd_read_toc_track_count(&toc) == PCE_CDB_SUCCESS &&
        toc.track == 0x01 && toc.track_end == 0x01);
  check(pce_cdb_cd_read_toc_track_sector(&toc, 0x01) == PCE_CDB_SUCCESS &&
        (toc.control & 0x04) && toc.hi == 0 && toc.md == 0 && toc.lo == 0);

  /* 4: read the first program sector to RAM, by sectors. */
  memset(BUFFER, 0, 2048);
  check(pce_cdb_cd_read(sector(2), PCE_CDB_ADDRESS, (uint16_t)BUFFER, 1) ==
            PCE_CDB_SUCCESS &&
        memcmp(BUFFER, PROGRAM, 64) == 0);

  /* 5: read 100 bytes only; the bytes after them stay as they were. */
  memset(BUFFER, 0xEE, 2048);
  check(pce_cdb_cd_read(sector(2), PCE_CDB_ADDRESS_BYTES, (uint16_t)BUFFER,
                        100) == PCE_CDB_SUCCESS &&
        memcmp(BUFFER, PROGRAM, 100) == 0 && BUFFER[100] == 0xEE &&
        BUFFER[2047] == 0xEE);

  /* 6: the RAM of a version 3 card is there. */
  uint8_t bank_start, bank_size;
  check(pce_cdb_ram_query(&bank_start, &bank_size) && bank_start == 0x68 &&
        bank_size == 3);

  /* 7: read 5 sectors into banks $68 and $69 through MPR 6. The read maps
   * the next bank when one is full. */
  check(pce_cdb_cd_read(sector(1), PCE_CDB_BANK_MPR6, 0x68, 5) ==
        PCE_CDB_SUCCESS);
  /* 8: MPR 6 now maps bank $69, which has the fifth sector. */
  uint8_t mpr6;
  asm volatile("tma #$40" : "=a"(mpr6));
  check(mpr6 == 0x69);
  /* 9: bank $68 has sector 1 (the boot information) and then sector 2
   * (the program). */
  pce_bank6_set(0x68);
  check(memcmp((const char *)0xC000 + 0x20, "PC Engine CD-ROM SYSTEM", 23) ==
            0 &&
        memcmp((const uint8_t *)0xC800, PROGRAM, 64) == 0);

  /* 10: read a sector into VRAM at $1000 and read it back. */
  check(pce_cdb_cd_read(sector(2), PCE_CDB_VRAM, 0x1000, 1) ==
        PCE_CDB_SUCCESS);
  pce_vdc_copy_from_vram(BUFFER, 0x1000, 64);
  check(memcmp(BUFFER, PROGRAM, 64) == 0);

  /* 12-16: the math calls. */
  check(pce_cdb_mul_u8(200, 100) == 20000);
  check(pce_cdb_mul_u16(1234, 5678) == 7006652ul);
  pce_cdb_divmod_s16_result_t sdiv = pce_cdb_divmod_s16(-100, 7);
  check(sdiv.quot == -14 && sdiv.rem == -2);
  pce_cdb_divmod_u16_result_t udiv = pce_cdb_divmod_u16(60000, 7);
  check(udiv.quot == 8571 && udiv.rem == 3);
  check(pce_cdb_sqrt(1000) == 31 && pce_cdb_bin_to_bcd(42) == 0x42 &&
        pce_cdb_bcd_to_bin(0x99) == 99);

  /* 17: the vertical blank hook runs, and ex_vsync waits for a frame. */
  pce_cdb_irq_set(PCE_CDB_ID_VBLANK, vsync_hook);
  pce_cdb_irq_enable(PCE_CDB_MASK_VBLANK);
  for (uint8_t i = 0; i < 4; i++)
    pce_cdb_wait_vblank();
  pce_cdb_irq_disable(PCE_CDB_MASK_VBLANK);
  check(vsync_hook_count >= 3 && vsync_hook_count <= 5);

  /* 18: the drive is ready. */
  check(pce_cdb_cd_not_ready() == PCE_CDB_SUCCESS);

  memcpy((char *)RESULT, "TestPass", 8);
  for (;;)
    pce_cdb_wait_vblank();
}
