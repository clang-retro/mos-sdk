; Open System Card for the PC Engine CD-ROM²: reset, BIOS calls and
; interrupts.
;
; Licensed under the Apache License, Version 2.0 with LLVM Exceptions,
; See https://github.com/llvm-mos/llvm-mos-sdk/blob/main/LICENSE for license
; information.

#include "syscard.h"

; Number of entries in the jump table. The last call in use is
; ma_div8u ($E0F0).
#define TABLE_ENTRIES 0x51

; The jump table at $E000. A CD program calls entry N with "jsr $E000+3*N".
; Each entry calls bios_entry, which finds N from its return address.
.section .bios_table,"ax",@progbits
.global __bios_table
__bios_table:
.rept TABLE_ENTRIES
	jsr bios_entry
.endr

.text

; Reset: set up the CPU and the memory map, clear RAM, then boot the disc.
.global __card_reset
__card_reset:
	sei
	csh
	cld
	lda #$ff		; MPR0: I/O
	tam #$01
	lda #$f8		; MPR1: RAM
	tam #$02
	ldx #$ff
	txs
	lda #$07		; Mask all interrupts.
	sta $1402
	stz $0c01	; Stop the timer.
	sta $1403	; Acknowledge the timer interrupt.
	stz $2000	; Clear $2000-$3FFF.
	tii $2000, $2001, #$1fff
	lda #<BOOT_SECTORS	; Soft stack of the boot code, below the
	sta $2000	; boot sectors.
	lda #>BOOT_SECTORS
	sta $2001
	jmp __card_boot

; Common code of all BIOS calls. The caller's A, X and Y go to CARD_A,
; CARD_X and CARD_Y, and the C code returns its results there and in
; CARD_C. The imaginary registers of the caller are kept in CARD_SAVE,
; because the C code of the card uses the same zero page registers.
bios_entry:
	sta CARD_A
	stx CARD_X
	sty CARD_Y
	pla			; Low byte of the address of the entry, plus 2.
	sta CARD_FN
	pla
	tii $2000, CARD_SAVE, #32
	jsr __card_call
	tii CARD_SAVE, $2000, #32
	lda CARD_C
	lsr a			; Carry from bit 0 of CARD_C.
	lda CARD_A
	ldx CARD_X
	ldy CARD_Y
	rts

; Start a program at the address in CARD_JUMP, with an empty stack and
; interrupts on. It does not return.
.global __card_start_program
__card_start_program:
	ldx #$ff
	txs
	cli
	jmp (CARD_JUMP)

; IRQ2: the CD unit and external hardware. The card polls the CD unit,
; so it only passes this interrupt to the program.
card_irq2:
	bbs0 mos8(BIOS_IRQ_MASK), 1f
	rti
1:	jmp (BIOS_VEC_IRQ2)

; IRQ1: the VDC. Count vertical blanks, read the joypads and call the
; vertical and horizontal blank hooks of the program.
card_irq1:
	bbs1 mos8(BIOS_IRQ_MASK), 9f
	pha
	phx
	phy
	lda mos16($0000)	; Read and acknowledge the VDC status.
	sta BIOS_VDC_STATUS
	and #$20
	beq 2f
	inc CARD_FRAMES
	jsr read_joypads
	bbr4 mos8(BIOS_IRQ_MASK), 2f
	jsr call_vsync_hook
2:	lda BIOS_VDC_STATUS
	and #$04
	beq 3f
	bbr6 mos8(BIOS_IRQ_MASK), 3f
	jsr call_hsync_hook
3:	ply
	plx
	pla
	rti
9:	jmp (BIOS_VEC_IRQ1)

call_vsync_hook:
	jmp (BIOS_VEC_VSYNC)
call_hsync_hook:
	jmp (BIOS_VEC_HSYNC)

; Timer interrupt.
card_timer:
	bbs2 mos8(BIOS_IRQ_MASK), 1f
	sta $1403	; Acknowledge.
	rti
1:	jmp (BIOS_VEC_TIMER)

; NMI. The PC Engine does not use it.
card_nmi:
	bbs3 mos8(BIOS_IRQ_MASK), 1f
	rti
1:	jmp (BIOS_VEC_NMI)

; Read the five joypads (through a multitap if there is one) into BIOS_JOY.
; Each byte has I, II, SELECT and RUN in bits 0-3 and UP, RIGHT, DOWN and
; LEFT in bits 4-7; a set bit is a pressed button. Pressed buttons that
; were not pressed in the last frame go to BIOS_JOY_TRG.
read_joypads:
	lda #$01		; Reset the multitap to the first port.
	sta $1000
	lda #$03
	sta $1000
	ldx #$00
1:	lda #$01		; SEL high: the directions.
	sta $1000
	pha			; A short delay for the pad.
	pla
	nop
	lda $1000
	asl a
	asl a
	asl a
	asl a
	sta CARD_TEMP
	stz $1000	; SEL low: the buttons.
	pha
	pla
	nop
	lda $1000
	and #$0f
	ora CARD_TEMP
	eor #$ff		; The pads give a low level for a pressed button.
	tay
	lda BIOS_JOY, x
	sta BIOS_JOY_OLD, x
	tya
	sta BIOS_JOY, x
	eor BIOS_JOY_OLD, x
	and BIOS_JOY, x
	sta BIOS_JOY_TRG, x
	inx
	cpx #$05
	bne 1b
	rts

; The CPU vectors.
.section .vectors,"a",@progbits
	.short card_irq2
	.short card_irq1
	.short card_timer
	.short card_nmi
	.short __card_reset

; Markers that emulators look for to find a version 3 card, which gives
; 192 KiB more RAM in banks $68-$7F.
.section .marker_version,"a",@progbits
	.ascii "VER. 3.00 OPEN"
.section .marker_system,"a",@progbits
	.ascii "PC Engine CD-ROM SYSTEM"
