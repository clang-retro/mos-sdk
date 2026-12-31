/*
 * Open System Card for the PC Engine CD-ROM².
 *
 * Licensed under the Apache License, Version 2.0 with LLVM Exceptions,
 * See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
 * information.
 */

/* Fixed addresses that the card, the CD programs and the assembly code
 * share. The addresses below 0x2240 are the ones that CD programs use; the
 * others are private to the card. This file is also included by the
 * assembly files, so it holds only #define lines. */

#ifndef SYSCARD_H
#define SYSCARD_H

/* BIOS work area in zero page, shared with CD programs. */
#define BIOS_CR_LO 0x20F3     /* VDC control register, low byte */
#define BIOS_CR_HI 0x20F4     /* VDC control register, high byte */
#define BIOS_IRQ_MASK 0x20F5  /* Which interrupts go to the program */
#define BIOS_VDC_STATUS 0x20F6 /* VDC status of the last interrupt */
#define BIOS_VDC_REG 0x20F7   /* Last VDC register that was selected */
#define BIOS_AL 0x20F8        /* Argument registers _AL to _DH */
#define BIOS_AH 0x20F9
#define BIOS_BL 0x20FA
#define BIOS_BH 0x20FB
#define BIOS_CL 0x20FC
#define BIOS_CH 0x20FD
#define BIOS_DL 0x20FE
#define BIOS_DH 0x20FF

/* Interrupt vectors in RAM, set with ex_setvec. */
#define BIOS_VEC_IRQ2 0x2200
#define BIOS_VEC_IRQ1 0x2202
#define BIOS_VEC_TIMER 0x2204
#define BIOS_VEC_NMI 0x2206
#define BIOS_VEC_VSYNC 0x2208
#define BIOS_VEC_HSYNC 0x220A
#define BIOS_VEC_SOFT_RESET 0x220C

/* Bits of BIOS_IRQ_MASK. */
#define IRQ_MASK_IRQ2 0x01
#define IRQ_MASK_IRQ1 0x02
#define IRQ_MASK_TIMER 0x04
#define IRQ_MASK_NMI 0x08
#define IRQ_MASK_VSYNC 0x10 /* Call the vertical blank hook. */
#define IRQ_MASK_HSYNC 0x40 /* Call the scanline hook. */

#define BIOS_SATB_ADDR 0x2214  /* VRAM address of the sprite table */
#define BIOS_JOY 0x2228        /* Joypad state, 5 pads */
#define BIOS_JOY_TRG 0x222D    /* Buttons pressed since the last frame */
#define BIOS_JOY_OLD 0x2232    /* Joypad state of the last frame */
#define BIOS_VRAM_BUSY 0x2272  /* Not zero while the card writes VRAM */

/* Private to the card. */
#define CARD_SAVE 0x2240      /* 32 bytes: imaginary registers of the caller */
#define CARD_A 0x2260         /* A, X, Y and carry of a BIOS call */
#define CARD_X 0x2261
#define CARD_Y 0x2262
#define CARD_C 0x2263
#define CARD_FN 0x2264        /* Low byte of the jump table return address */
#define CARD_FRAMES 0x2265    /* Count of vertical blanks */
#define CARD_JUMP 0x2266      /* 2 bytes: address that cd_exec jumps to */
#define CARD_TEMP 0x2268      /* Used by the interrupt code */
#define CARD_RAM_START 0x2273 /* C data of the card */
#define CARD_RAM_END 0x22D0

/* Where the card reads the first two sectors of the data track. */
#define BOOT_SECTORS 0x2800
#define BOOT_INFO 0x3000

#endif
