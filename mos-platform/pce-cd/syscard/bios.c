/*
 * Open System Card for the PC Engine CD-ROM²: the BIOS calls.
 *
 * Licensed under the Apache License, Version 2.0 with LLVM Exceptions,
 * See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
 * information.
 */

/* Each call gets its arguments in A, X, Y and the _AL to _DH bytes, the
 * same as the calls of the System Card. The calls that the card does not
 * have return CD_INVALID_COMMAND in A and set the carry. */

#include "card.h"
#include <pce.h>

void __pce_vdc_init(void);

#define AL REG8(BIOS_AL)
#define AH REG8(BIOS_AH)
#define BL REG8(BIOS_BL)
#define BH REG8(BIOS_BH)
#define CL REG8(BIOS_CL)
#define CH REG8(BIOS_CH)
#define DL REG8(BIOS_DL)
#define DH REG8(BIOS_DH)
#define AX REG16(BIOS_AL)
#define BX REG16(BIOS_BL)
#define CX REG16(BIOS_CL)
#define DX REG16(BIOS_DL)

#define RA REG8(CARD_A)
#define RX REG8(CARD_X)
#define RY REG8(CARD_Y)
#define RC REG8(CARD_C)

/* The calls, by their number in the jump table. */
enum {
  CD_BOOT = 0x00,
  CD_RESET = 0x01,
  CD_BASE = 0x02,
  CD_READ = 0x03,
  CD_SEEK = 0x04,
  CD_EXEC = 0x05,
  CD_PLAY = 0x06,
  CD_SEARCH = 0x07,
  CD_PAUSE = 0x08,
  CD_STAT = 0x09,
  CD_SUBQ = 0x0A,
  CD_DINFO = 0x0B,
  CD_CONTNTS = 0x0C,
  CD_FADE = 0x0F,
  EX_GETVER = 0x1E,
  EX_SETVEC = 0x1F,
  EX_JOYSNS = 0x21,
  EX_SCRSIZ = 0x23,
  EX_SCRMOD = 0x25,
  EX_IMODE = 0x26,
  EX_VMODE = 0x27,
  EX_HMODE = 0x28,
  EX_VSYNC = 0x29,
  EX_RCRON = 0x2A,
  EX_RCROFF = 0x2B,
  EX_IRQON = 0x2C,
  EX_IRQOFF = 0x2D,
  EX_BGON = 0x2E,
  EX_BGOFF = 0x2F,
  EX_SPRON = 0x30,
  EX_SPROFF = 0x31,
  EX_DSPON = 0x32,
  EX_DSPOFF = 0x33,
  EX_DMAMOD = 0x34,
  EX_SPRDMA = 0x35,
  EX_SETRCR = 0x38,
  EX_SETRED = 0x39,
  EX_SETWRT = 0x3A,
  EX_BINBCD = 0x3C,
  EX_BCDBIN = 0x3D,
  EX_RND = 0x3E,
  MA_MUL8U = 0x3F,
  MA_MUL8S = 0x40,
  MA_MUL16U = 0x41,
  MA_DIV16S = 0x42,
  MA_DIV16U = 0x43,
  MA_SQRT = 0x44,
  EX_MEMOPEN = 0x4A,
  MA_MUL16S = 0x4F,
  MA_DIV8U = 0x50,
};

/* Data of the card in RAM. The reset code clears it. */
static uint32_t record_base;  /* First sector of the data track (cd_base). */
static uint16_t random_state; /* State of ex_rnd. */

/**
 * Set the first sector of the data track, which cd_read counts from.
 *
 * @param lba The logical block address.
 */
void card_set_base(uint32_t lba) { record_base = lba; }

/**
 * Convert a BCD byte to binary.
 *
 * @param value The BCD byte.
 * @return The binary value.
 */
uint8_t bcd_to_bin(uint8_t value) {
  return (value >> 4) * 10 + (value & 0x0F);
}

/**
 * Convert a binary byte to BCD.
 *
 * @param value The value, 0 to 99.
 * @return The BCD byte.
 */
static uint8_t bin_to_bcd(uint8_t value) {
  uint8_t tens = 0;
  while (value >= 10) {
    value -= 10;
    tens++;
  }
  return (tens << 4) | value;
}

/**
 * Convert a disc time to a logical block address.
 *
 * @param m Minutes.
 * @param s Seconds.
 * @param f Frames (1/75 second).
 * @return The logical block address (the time less the 2 second lead-in).
 */
uint32_t msf_to_lba(uint8_t m, uint8_t s, uint8_t f) {
  return ((uint32_t)(m * 60u + s) * 75u + f) - 150u;
}

/**
 * Map a bank at one of the MPRs 2 to 6.
 *
 * @param mpr The MPR number, 2 to 6.
 * @param bank The bank.
 */
void set_mpr(uint8_t mpr, uint8_t bank) {
  switch (mpr) {
  case 2:
    asm volatile("tam #$04" : : "a"(bank));
    break;
  case 3:
    asm volatile("tam #$08" : : "a"(bank));
    break;
  case 4:
    asm volatile("tam #$10" : : "a"(bank));
    break;
  case 5:
    asm volatile("tam #$20" : : "a"(bank));
    break;
  case 6:
    asm volatile("tam #$40" : : "a"(bank));
    break;
  }
}

/**
 * Write a VDC register and record the selected register for the program.
 *
 * @param reg The register.
 * @param value The value.
 */
static void vdc_write(uint8_t reg, uint16_t value) {
  REG8(BIOS_VDC_REG) = reg;
  REG8(0x0000) = reg;
  REG16(0x0002) = value;
}

/** Write the VDC control register from its copy at BIOS_CR_LO. */
static void vdc_write_control(void) { vdc_write(5, REG16(BIOS_CR_LO)); }

/**
 * Set or clear bits of the VDC control register.
 *
 * @param bits The bits.
 * @param on true to set the bits, false to clear them.
 */
static void vdc_control_bits(uint16_t bits, bool on) {
  if (on)
    REG16(BIOS_CR_LO) |= bits;
  else
    REG16(BIOS_CR_LO) &= ~bits;
  vdc_write_control();
}

/**
 * Set the color of the screen border and of the empty screen.
 *
 * @param color The color, in the VCE format (GGGRRRBBB).
 */
void set_backdrop(uint16_t color) {
  REG16(0x0402) = 0x000;
  REG16(0x0404) = color;
  REG16(0x0402) = 0x100;
  REG16(0x0404) = color;
}

/** Put the VDC and the VCE in a known state: 256x224, screen off. */
void card_vdc_init(void) {
  __pce_vdc_init();
  pce_vdc_set_resolution(256, 224, 0);
  REG16(BIOS_CR_LO) = 0;
  vdc_write_control();
}

/** Wait for the next vertical blank. Interrupts must be on. */
static void wait_vsync(void) {
  uint8_t frame = REG8(CARD_FRAMES);
  asm volatile("cli");
  while (REG8(CARD_FRAMES) == frame)
    ;
}

/**
 * Get the sector in _CL (high), _CH and _DL (low), relative to cd_base.
 *
 * @return The logical block address on the disc.
 */
static uint32_t arg_sector(void) {
  return record_base + (((uint32_t)CL << 16) | ((uint16_t)CH << 8) | DL);
}

/**
 * Make a sink from the address type in _DH, the address in _BX and the
 * length in _AX, as cd_read gets them.
 *
 * @param sink Gets the sink.
 * @param count Gets the number of sectors to read.
 * @return CD_OK, or CD_INVALID_ADDRESS.
 */
static uint8_t arg_sink(cd_sink *sink, uint8_t *count) {
  uint8_t type = DH;
  sink->limit = 0;
  sink->address = BX;
  *count = AL;
  if (type == 0x00 || type == 0xFE) {
    /* The length is in bytes. */
    uint16_t bytes = AX;
    sink->limit = bytes;
    *count = (uint8_t)((bytes + 2047u) >> 11);
    sink->kind = type ? SINK_VRAM : SINK_MEMORY;
  } else if (type == 0x01) {
    sink->kind = SINK_MEMORY;
  } else if (type >= 0x02 && type <= 0x06) {
    sink->kind = SINK_BANKS;
    sink->mpr = type;
    sink->bank = BL;
    sink->address = (uint16_t)type << 13;
  } else if (type == 0xFF) {
    sink->kind = SINK_VRAM;
  } else {
    return CD_INVALID_ADDRESS;
  }
  return *count ? CD_OK : CD_INVALID_ADDRESS;
}

/**
 * cd_read and cd_exec: read sectors to memory or VRAM.
 *
 * @param exec true to jump to the data after a good read.
 * @return CD_OK, or an error code.
 */
static uint8_t do_cd_read(bool exec) {
  cd_sink sink;
  uint8_t count;
  uint8_t result = arg_sink(&sink, &count);
  if (result == CD_OK)
    result = cd_read_sectors(arg_sector(), count, &sink);
  if (result == CD_OK && exec && sink.kind != SINK_VRAM) {
    REG16(CARD_JUMP) = sink.address;
    __card_start_program();
  }
  return result;
}

/**
 * Build a NEC audio command (0xD8 or 0xD9) from a position.
 *
 * @param cmd Gets the 10 command bytes.
 * @param op The command: 0xD8 (start) or 0xD9 (end).
 * @param mode The play mode for byte 1.
 * @param type The position type: 0x00 sector, 0x40 time, 0x80 track.
 * @param hi The high byte of the position (or minutes, or track).
 * @param md The middle byte (or seconds).
 * @param lo The low byte (or frames).
 */
static void audio_command(uint8_t *cmd, uint8_t op, uint8_t mode,
                          uint8_t type, uint8_t hi, uint8_t md, uint8_t lo) {
  for (uint8_t i = 0; i < 10; i++)
    cmd[i] = 0;
  cmd[0] = op;
  cmd[1] = mode;
  cmd[9] = type;
  if (type == 0x00) {
    cmd[3] = hi;
    cmd[4] = md;
    cmd[5] = lo;
  } else {
    cmd[2] = hi;
    cmd[3] = md;
    cmd[4] = lo;
  }
}

/**
 * cd_play: play CD audio from the position in _AL, _AH, _BL (type in _BH)
 * to the position in _CL, _CH, _DL (type and play mode in _DH).
 *
 * @return CD_OK, or an error code.
 */
static uint8_t do_cd_play(void) {
  uint8_t cmd[10];
  uint8_t end_type = DH & 0xC0;
  uint8_t mode = DH & 0x03;
  uint8_t result;
  if (end_type == 0xC0) {
    /* Play to the end of the disc. */
    audio_command(cmd, 0xD8, mode ? mode : 1, BH & 0xC0, AL, AH, BL);
    return cd_command_in(cmd, 0, 0);
  }
  audio_command(cmd, 0xD8, 0, BH & 0xC0, AL, AH, BL);
  result = cd_command_in(cmd, 0, 0);
  if (result != CD_OK)
    return result;
  audio_command(cmd, 0xD9, mode, end_type, CL, CH, DL);
  return cd_command_in(cmd, 0, 0);
}

/**
 * cd_dinfo: read the table of contents into the buffer at _BX.
 * _AL is the kind: 0 first and last track, 1 disc length, 2 track start
 * time, 3 track start sector. _AH is the track (BCD) for kinds 2 and 3.
 *
 * @return CD_OK, or an error code.
 */
static uint8_t do_cd_dinfo(void) {
  uint8_t *buffer = (uint8_t *)BX;
  uint8_t kind = AL;
  if (kind == 3) {
    uint32_t lba;
    uint8_t control;
    uint8_t result = cd_track_info(AH, &lba, &control);
    if (result == CD_OK) {
      buffer[0] = (uint8_t)(lba >> 16);
      buffer[1] = (uint8_t)(lba >> 8);
      buffer[2] = (uint8_t)lba;
      buffer[3] = control;
    }
    return result;
  }
  if (kind > 3)
    return CD_INVALID_COMMAND;
  uint8_t cmd[10] = {0xDE, kind, AH, 0, 0, 0, 0, 0, 0, 0};
  return cd_command_in(cmd, buffer, 4);
}

/**
 * Multiply two unsigned 16-bit values without a library call.
 *
 * @param a The first value.
 * @param b The second value.
 * @return The 32-bit product.
 */
static uint32_t mul16(uint16_t a, uint16_t b) {
  uint32_t product = 0;
  uint32_t addend = a;
  while (b) {
    if (b & 1)
      product += addend;
    addend <<= 1;
    b >>= 1;
  }
  return product;
}

/**
 * Divide two unsigned 16-bit values: quotient to _CX, remainder to _DX.
 *
 * @param a The dividend.
 * @param b The divisor. A divisor of 0 sets the carry.
 */
static void div16(uint16_t a, uint16_t b) {
  if (!b) {
    RC = 1;
    return;
  }
  uint16_t quotient = 0, remainder = 0;
  for (uint8_t i = 0; i < 16; i++) {
    remainder = (remainder << 1) | (a >> 15);
    a <<= 1;
    quotient <<= 1;
    if (remainder >= b) {
      remainder -= b;
      quotient |= 1;
    }
  }
  CX = quotient;
  DX = remainder;
}

/** Run the math and number calls. */
static void math_call(uint8_t fn) {
  switch (fn) {
  case EX_BINBCD:
    if (RA > 99)
      RC = 1;
    else
      RA = bin_to_bcd(RA);
    break;
  case EX_BCDBIN:
    if ((RA & 0x0F) > 9 || RA > 0x99)
      RC = 1;
    else
      RA = bcd_to_bin(RA);
    break;
  case EX_RND:
    /* A 16-bit xorshift generator. */
    if (!random_state)
      random_state = 0xACE1;
    random_state ^= random_state << 7;
    random_state ^= random_state >> 9;
    random_state ^= random_state << 8;
    RA = (uint8_t)random_state;
    break;
  case MA_MUL8U:
    CX = (uint16_t)mul16(AL, BL);
    break;
  case MA_MUL8S:
    CX = (uint16_t)((int16_t)(int8_t)AL * (int16_t)(int8_t)BL);
    break;
  case MA_MUL16U: {
    uint32_t product = mul16(AX, BX);
    CX = (uint16_t)product;
    DX = (uint16_t)(product >> 16);
  } break;
  case MA_MUL16S: {
    int16_t a = (int16_t)AX, b = (int16_t)BX;
    bool negative = (a < 0) != (b < 0);
    uint32_t product = mul16(a < 0 ? -a : a, b < 0 ? -b : b);
    if (negative)
      product = -product;
    CX = (uint16_t)product;
    DX = (uint16_t)(product >> 16);
  } break;
  case MA_DIV16U:
    div16(AX, BX);
    break;
  case MA_DIV16S: {
    int16_t a = (int16_t)AX, b = (int16_t)BX;
    div16(a < 0 ? -a : a, b < 0 ? -b : b);
    /* The quotient is negative when the signs differ; the remainder has the
     * sign of the dividend. */
    if ((a < 0) != (b < 0))
      CX = -CX;
    if (a < 0)
      DX = -DX;
  } break;
  case MA_DIV8U:
    div16(AL, BL);
    break;
  case MA_SQRT: {
    /* The integer square root of _AX, to _CL. */
    uint16_t value = AX;
    uint8_t root = 0;
    for (uint8_t bit = 0x80; bit; bit >>= 1) {
      uint8_t trial = root | bit;
      if (mul16(trial, trial) <= value)
        root = trial;
    }
    CL = root;
  } break;
  }
}

/** Run the video and interrupt calls. */
static void video_call(uint8_t fn) {
  switch (fn) {
  case EX_SETVEC:
    if (RA <= 6)
      REG16(BIOS_VEC_IRQ2 + 2 * RA) = ((uint16_t)RY << 8) | RX;
    break;
  case EX_JOYSNS:
    /* The interrupt code reads the joypads at each vertical blank. */
    break;
  case EX_SCRSIZ: {
    /* Background size: width in bits 0-1, height in bit 2. */
    uint8_t size = ((RA & 0x03) << 4) | ((RA & 0x04) << 4);
    vdc_write(9, size);
  } break;
  case EX_SCRMOD:
    pce_vdc_set_width_tiles(RX, RA ? VCE_PIXEL_CLOCK_7MHZ : 0);
    pce_vdc_set_height(RY << 3);
    break;
  case EX_IMODE:
    REG8(BIOS_CR_HI) = (REG8(BIOS_CR_HI) & ~0x18) | ((RA & 0x03) << 3);
    vdc_write_control();
    break;
  case EX_VMODE:
    REG8(BIOS_CR_HI) = (REG8(BIOS_CR_HI) & ~0x18) | 0x08;
    vdc_write_control();
    break;
  case EX_HMODE:
    REG8(BIOS_CR_HI) &= ~0x18;
    vdc_write_control();
    break;
  case EX_VSYNC:
    wait_vsync();
    break;
  case EX_RCRON:
  case EX_RCROFF:
    vdc_control_bits(VDC_CONTROL_IRQ_SCANLINE, fn == EX_RCRON);
    break;
  case EX_IRQON:
  case EX_IRQOFF:
    vdc_control_bits(VDC_CONTROL_IRQ_VBLANK, fn == EX_IRQON);
    break;
  case EX_BGON:
  case EX_BGOFF:
    vdc_control_bits(VDC_CONTROL_ENABLE_BG, fn == EX_BGON);
    break;
  case EX_SPRON:
  case EX_SPROFF:
    vdc_control_bits(VDC_CONTROL_ENABLE_SPRITE, fn == EX_SPRON);
    break;
  case EX_DSPON:
  case EX_DSPOFF:
    vdc_control_bits(VDC_CONTROL_ENABLE_BG | VDC_CONTROL_ENABLE_SPRITE,
                     fn == EX_DSPON);
    break;
  case EX_DMAMOD:
    vdc_write(0x0F, RA);
    break;
  case EX_SPRDMA:
    vdc_write(0x13, REG16(BIOS_SATB_ADDR));
    break;
  case EX_SETRCR:
    vdc_write(6, ((uint16_t)RX << 8) | RA);
    break;
  case EX_SETRED:
  case EX_SETWRT:
    vdc_write(fn == EX_SETRED ? 1 : 0, ((uint16_t)RX << 8) | RA);
    REG8(BIOS_VDC_REG) = 2;
    REG8(0x0000) = 2;
    break;
  }
}

/**
 * ex_memopen: find the RAM of a version 3 card in banks $68-$7F.
 * Clears the carry and gives the first bank in A and the size in 64 KiB
 * units in X when the RAM is there.
 */
static void memopen(void) {
  /* Write a pattern to bank $68 through MPR 2 and read it back. */
  uint8_t old;
  asm volatile("tma #$04" : "=a"(old));
  set_mpr(2, 0x68);
  volatile uint8_t *probe = (volatile uint8_t *)0x4000;
  uint8_t keep = *probe;
  *probe = 0x5A;
  bool present = *probe == 0x5A;
  *probe = 0xA5;
  present = present && *probe == 0xA5;
  *probe = keep;
  set_mpr(2, old);
  if (present) {
    RA = 0x68;
    RX = 3;
  } else {
    RC = 1;
  }
}

/**
 * Run one BIOS call. bios_entry (entry.S) puts the low byte of the
 * return address of the jump table entry in CARD_FN.
 */
void __card_call(void) {
  uint8_t fn = (uint8_t)(REG8(CARD_FN) - 2) / 3;
  RC = 0;

  switch (fn) {
  case CD_BOOT:
    asm volatile("jmp __card_reset");
    break;
  case CD_RESET:
    cd_hw_reset();
    RA = cd_test_unit_ready();
    break;
  case CD_BASE:
    if ((BH & 0x03) != 0x03)
      record_base = ((uint32_t)AL << 16) | ((uint16_t)AH << 8) | BL;
    break;
  case CD_READ:
  case CD_EXEC:
    RA = do_cd_read(fn == CD_EXEC);
    break;
  case CD_SEEK: {
    /* A read of one sector moves the head. */
    cd_sink none = {SINK_NONE, 0, 0, 0, 0};
    RA = cd_read_sectors(arg_sector(), 1, &none);
  } break;
  case CD_PLAY:
    RA = do_cd_play();
    break;
  case CD_SEARCH: {
    uint8_t cmd[10];
    audio_command(cmd, 0xD8, (BH & 0x02) ? 1 : 0, BH & 0xC0, AL, AH, BL);
    RA = cd_command_in(cmd, 0, 0);
  } break;
  case CD_PAUSE: {
    static const uint8_t cmd[10] = {0xDA, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    RA = cd_command_in(cmd, 0, 0);
  } break;
  case CD_STAT:
    RA = RA ? cd_test_unit_ready() : (REG8(0x1800) & 0x80);
    break;
  case CD_SUBQ: {
    static const uint8_t cmd[10] = {0xDD, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    RA = cd_command_in(cmd, (uint8_t *)BX, 10);
  } break;
  case CD_DINFO:
    RA = do_cd_dinfo();
    break;
  case CD_CONTNTS:
    RA = cd_test_unit_ready();
    break;
  case CD_FADE:
    REG8(0x180F) = RA;
    break;
  case EX_GETVER:
    RX = 3;
    RY = 0;
    break;
  case EX_MEMOPEN:
    memopen();
    break;
  default:
    if (fn >= EX_BINBCD && fn <= MA_SQRT)
      math_call(fn);
    else if (fn == MA_MUL16S || fn == MA_DIV8U)
      math_call(fn);
    else if (fn >= EX_SETVEC && fn <= EX_SETWRT)
      video_call(fn);
    else {
      RA = CD_INVALID_COMMAND;
      RC = 1;
    }
    break;
  }
}
