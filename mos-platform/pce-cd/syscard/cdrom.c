/*
 * Open System Card for the PC Engine CD-ROM²: the CD unit.
 *
 * Licensed under the Apache License, Version 2.0 with LLVM Exceptions,
 * See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
 * information.
 */

/* The CD unit is a SCSI target behind the registers at $1800. The card
 * polls the bus phases and does not use the CD interrupts. */

#include "card.h"

#define CD_STATUS REG8(0x1800)  /* Read: bus signals. Write: select. */
#define CD_DATA REG8(0x1801)    /* Bus data. */
#define CD_CONTROL REG8(0x1802) /* Bit 7: ACK. Bits 2-6: interrupt mask. */
#define CD_RESET REG8(0x1804)   /* Bit 1: bus reset. */
#define CD_DATA_ACK REG8(0x1808) /* Read: bus data, with an automatic ACK. */

#define BUS_BSY 0x80
#define BUS_REQ 0x40
#define BUS_MSG 0x20
#define BUS_CD 0x10
#define BUS_IO 0x08
#define BUS_PHASE (BUS_MSG | BUS_CD | BUS_IO)

#define PHASE_DATA_IN BUS_IO
#define PHASE_COMMAND BUS_CD
#define PHASE_STATUS (BUS_CD | BUS_IO)
#define PHASE_MESSAGE_IN (BUS_MSG | BUS_CD | BUS_IO)

#define SECTOR_SIZE 2048

/**
 * Wait until the target asks for a transfer.
 *
 * @return The bus phase (BUS_MSG, BUS_CD and BUS_IO bits), or 0xFF when the
 *         target freed the bus.
 */
static uint8_t wait_request(void) {
  for (;;) {
    uint8_t status = CD_STATUS;
    if (!(status & BUS_BSY))
      return 0xFF;
    if (status & BUS_REQ)
      return status & BUS_PHASE;
  }
}

/** Send one ACK pulse for the byte on the bus. */
static void acknowledge(void) {
  CD_CONTROL = 0x80;
  CD_CONTROL = 0x00;
}

/** Reset the CD unit and its bus. */
void cd_hw_reset(void) {
  CD_CONTROL = 0x00;
  CD_RESET = 0x02;
  for (volatile uint8_t i = 0; i < 100; i++)
    ;
  CD_RESET = 0x00;
}

/** The state of one data transfer from the target into a sink. */
typedef struct {
  cd_sink sink;
  uint16_t kept;    /* Bytes kept so far. */
  uint8_t *pointer; /* SINK_MEMORY, SINK_BANKS: next byte. */
  uint8_t high;     /* SINK_VRAM: 1 when the next byte is the high byte. */
} transfer;

/**
 * Start a transfer: map the first bank or set the VRAM write address.
 *
 * @param t The transfer.
 */
static void transfer_start(transfer *t) {
  t->kept = 0;
  t->high = 0;
  t->pointer = (uint8_t *)t->sink.address;
  if (t->sink.kind == SINK_BANKS) {
    set_mpr(t->sink.mpr, t->sink.bank);
    t->pointer = (uint8_t *)((uint16_t)t->sink.mpr << 13);
  } else if (t->sink.kind == SINK_VRAM) {
    REG8(BIOS_VRAM_BUSY) = 1;
    REG8(BIOS_VDC_REG) = 0;
    REG8(0x0000) = 0; /* MAWR: VRAM write address. */
    REG16(0x0002) = t->sink.address;
    REG8(BIOS_VDC_REG) = 2;
    REG8(0x0000) = 2; /* VRAM data. */
  }
}

/**
 * Put one byte of the transfer into its sink.
 *
 * @param t The transfer.
 * @param value The byte.
 */
static void transfer_put(transfer *t, uint8_t value) {
  if (t->sink.limit && t->kept >= t->sink.limit)
    return;
  t->kept++;
  switch (t->sink.kind) {
  case SINK_NONE:
    break;
  case SINK_MEMORY:
    *t->pointer++ = value;
    break;
  case SINK_BANKS:
    *t->pointer++ = value;
    if (((uint16_t)t->pointer & 0x1FFF) == 0) {
      /* The bank is full: map the next one at the same place. */
      t->sink.bank++;
      set_mpr(t->sink.mpr, t->sink.bank);
      t->pointer -= 0x2000;
    }
    break;
  case SINK_VRAM:
    /* The VDC writes the word when it gets the high byte. */
    if (t->high)
      REG8(0x0003) = value;
    else
      REG8(0x0002) = value;
    t->high ^= 1;
    break;
  }
}

/**
 * Run one SCSI command on the CD unit.
 *
 * @param cmd The command bytes.
 * @param cmd_size The number of command bytes.
 * @param t The transfer that gets the data, or NULL to discard it.
 * @return CD_OK if the target gave a good status, or an error code.
 */
static uint8_t run_command(const uint8_t *cmd, uint8_t cmd_size,
                           transfer *t) {
  uint8_t status = CD_READ_ERROR;
  uint8_t sent = 0;

  /* Arbitration and selection: our ID (7) and the target ID (0). */
  CD_CONTROL = 0x00;
  CD_DATA = 0x81;
  CD_STATUS = 0x81;

  for (;;) {
    uint8_t phase = wait_request();
    switch (phase) {
    case 0xFF:
      return status;
    case PHASE_COMMAND:
      CD_DATA = sent < cmd_size ? cmd[sent] : 0;
      sent++;
      acknowledge();
      break;
    case PHASE_DATA_IN:
      if (t)
        transfer_put(t, CD_DATA_ACK);
      else
        (void)CD_DATA_ACK;
      break;
    case PHASE_STATUS:
      status = CD_DATA ? CD_NOT_READY : CD_OK;
      acknowledge();
      break;
    case PHASE_MESSAGE_IN:
      (void)CD_DATA;
      acknowledge();
      break;
    default:
      /* Data out and message out are not used: send zeros. */
      CD_DATA = 0;
      acknowledge();
      break;
    }
  }
}

/**
 * Check that the CD unit has a disc and is ready.
 *
 * @return CD_OK, or CD_NOT_READY.
 */
uint8_t cd_test_unit_ready(void) {
  static const uint8_t cmd[6] = {0x00, 0, 0, 0, 0, 0};
  return run_command(cmd, sizeof(cmd), 0);
}

/**
 * Read sectors from the disc.
 *
 * @param lba The first sector, as a logical block address on the disc.
 * @param count The number of sectors, 1 to 255.
 * @param sink Where the data goes.
 * @return CD_OK, or an error code.
 */
uint8_t cd_read_sectors(uint32_t lba, uint8_t count, const cd_sink *sink) {
  uint8_t cmd[6] = {0x08, (uint8_t)(lba >> 16) & 0x1F, (uint8_t)(lba >> 8),
                    (uint8_t)lba, count, 0};
  transfer t;
  t.sink = *sink;
  transfer_start(&t);
  uint8_t result = run_command(cmd, sizeof(cmd), &t);
  REG8(BIOS_VRAM_BUSY) = 0;
  return result;
}

/**
 * Run a 10-byte command that returns a few bytes of data.
 *
 * @param cmd The 10 command bytes.
 * @param buffer Where the data goes.
 * @param size The size of the buffer; more data is discarded.
 * @return CD_OK, or an error code.
 */
uint8_t cd_command_in(const uint8_t *cmd, uint8_t *buffer, uint8_t size) {
  transfer t;
  t.sink.kind = buffer ? SINK_MEMORY : SINK_NONE;
  t.sink.address = (uint16_t)buffer;
  t.sink.limit = size;
  transfer_start(&t);
  return run_command(cmd, 10, &t);
}

/**
 * Get the start and the type of a track from the table of contents.
 *
 * @param track_bcd The track number, in BCD.
 * @param lba Gets the logical block address of the start of the track.
 * @param control Gets the track type: bit 2 is set for a data track.
 * @return CD_OK, or an error code.
 */
uint8_t cd_track_info(uint8_t track_bcd, uint32_t *lba, uint8_t *control) {
  uint8_t cmd[10] = {0xDE, 0x02, track_bcd, 0, 0, 0, 0, 0, 0, 0};
  uint8_t msf[4];
  uint8_t result = cd_command_in(cmd, msf, sizeof(msf));
  if (result != CD_OK)
    return result;
  *lba = msf_to_lba(bcd_to_bin(msf[0]), bcd_to_bin(msf[1]),
                    bcd_to_bin(msf[2]));
  *control = msf[3];
  return CD_OK;
}
