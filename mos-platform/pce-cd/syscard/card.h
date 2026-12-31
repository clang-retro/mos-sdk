/*
 * Open System Card for the PC Engine CD-ROM²: C interfaces.
 *
 * Licensed under the Apache License, Version 2.0 with LLVM Exceptions,
 * See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
 * information.
 */

#ifndef CARD_H
#define CARD_H

#include "syscard.h"
#include <stdbool.h>
#include <stdint.h>

#define REG8(addr) (*(volatile uint8_t *)(addr))
#define REG16(addr) (*(volatile uint16_t *)(addr))

/* Error codes of the CD BIOS calls. */
#define CD_OK 0x00
#define CD_NOT_READY 0x04
#define CD_READ_ERROR 0x11
#define CD_NOT_DATA_TRACK 0x1D
#define CD_INVALID_COMMAND 0x20
#define CD_INVALID_ADDRESS 0x21

/* Where the data of a CD read goes (see cd_read_sectors). */
typedef enum {
  SINK_NONE,   /* Discard the data. */
  SINK_MEMORY, /* Write to memory at the CPU address in "address". */
  SINK_BANKS,  /* Write to the banks from "bank" on, through MPR "mpr". */
  SINK_VRAM,   /* Write to VRAM at the word address in "address". */
} sink_kind;

typedef struct {
  sink_kind kind;
  uint8_t mpr;      /* SINK_BANKS: MPR number, 2 to 6. */
  uint8_t bank;     /* SINK_BANKS: first bank. */
  uint16_t address; /* SINK_MEMORY: first CPU address; SINK_VRAM: VRAM. */
  uint16_t limit;   /* Bytes to keep; the rest is discarded. 0: keep all. */
} cd_sink;

/* CD unit (cdrom.c). */
void cd_hw_reset(void);
uint8_t cd_test_unit_ready(void);
uint8_t cd_read_sectors(uint32_t lba, uint8_t count, const cd_sink *sink);
uint8_t cd_command_in(const uint8_t *cmd, uint8_t *buffer, uint8_t size);
uint8_t cd_track_info(uint8_t track_bcd, uint32_t *lba, uint8_t *control);

/* Helpers (bios.c). */
void card_set_base(uint32_t lba);
uint8_t bcd_to_bin(uint8_t value);
uint32_t msf_to_lba(uint8_t m, uint8_t s, uint8_t f);
void set_mpr(uint8_t mpr, uint8_t bank);
void set_backdrop(uint16_t color);
void card_vdc_init(void);

/* Assembly (entry.S). */
__attribute__((noreturn)) void __card_start_program(void);

#endif
