# PC Engine CD (TurboGrafx-CD)

The `pce-cd` platform makes programs for the PC Engine CD-ROM² and the
TurboGrafx-CD. The CPU is the HuC6280, a 65C02 with more instructions and
a memory mapper. The program loads from the disc into the CD RAM of the
System Card.

## Make a disc

Compile the program with `mos-pce-cd-clang`. Give the name of the CD image
or of the cue sheet as the output:

    mos-pce-cd-clang -Os game.c -o game.cue

After the link, the driver runs `pce-mkcd`. `pce-mkcd` writes these files:

- `game.iso`: the data track. Sector 1 has the boot data that the System
  Card reads. The program starts at sector 2.
- `game.cue`: the cue sheet. Emulators and disc burners open this file.
- `game.cue.elf`: the ELF file, for the debugger.

If the output name ends in `.iso`, the cue sheet is `game.cue` and the
ELF file is `game.iso.elf`. If the output name has no extension, the
CD image has that name.

The SDK does not include a sector 0 from a vendor. Sector 0 is empty.
The System Card does not read it.

### Add CD audio tracks

Run `pce-mkcd` again on the ELF file. Give one `--audio` option for each
audio track:

    pce-mkcd --cue game.cue --audio title.wav --audio level1.wav \
      game.iso game.cue.elf

The audio tracks follow the data track, in the sequence of the options.
A `.wav` file must be 44.1 kHz, 16-bit, stereo. A file with a different
extension is raw CD audio (`BINARY` in the cue sheet).

### More `pce-mkcd` options

| Option | Function |
|---|---|
| `--title NAME` | Sets the program name in the boot sector (22 characters). The default is the file name. |
| `--ipl FILE` | Uses `FILE` as sector 0. |
| `--cue FILE` | Writes a cue sheet. |
| `--audio FILE` | Adds an audio track. Use it with `--cue`. |
| `-q`, `-v` | Shows fewer or more messages. |

## The BIOS

`<pce-cd.h>` declares the `pce_cdb_*` functions. Each function calls the
BIOS of the System Card. The program can read sectors into RAM, into
banks or into video RAM, play CD audio, read the table of contents, and
use the video, interrupt and math functions of the BIOS.

To change the vertical blank interrupt, set a hook with
`pce_cdb_irq_set(PCE_CDB_ID_VBLANK, hook)` and enable it with
`pce_cdb_irq_enable(PCE_CDB_MASK_VBLANK)`. The BIOS calls the hook with
`jsr`, thus the hook must end with `rts`. Write the hook in assembly, or
save the imaginary registers that it uses.

## The open System Card

A real System Card contains a vendor ROM. The SDK cannot include it. The
SDK thus has its own System Card, `share/pce-cd/opencard.pce`. It is a
256 KiB HuCard image that we wrote. The source is in
`mos-platform/pce-cd/syscard`. The SDK uses it to test CD programs in
MAME:

    mame pce -cart $PREFIX/share/pce-cd/opencard.pce -cdrom game.cue

The open card does these steps when it starts:

1. It finds the first data track in the table of contents.
2. It reads the boot data from sector 1 of that track.
3. It loads the program into the CD RAM and sets the MPR registers.
4. It starts the program.

If an error occurs, the screen color shows the error:

| Color | Error |
|---|---|
| Red | The disc has no data track. |
| Magenta | Sector 1 has no boot data. |
| Yellow | The card cannot read the disc. |

The open card is version 3.00. MAME then gives the program the 192 KiB
of Super CD RAM (banks `$68` to `$7F`).

### BIOS functions of the open card

| Function | Status |
|---|---|
| CD: `cd_boot`, `cd_reset`, `cd_base`, `cd_read`, `cd_seek`, `cd_exec`, `cd_play`, `cd_search`, `cd_pause`, `cd_stat`, `cd_subq`, `cd_dinfo`, `cd_contnts`, `cd_fade` | Done |
| Video and interrupts: `ex_setvec`, `ex_scrsiz`, `ex_scrmod`, `ex_imode`, `ex_vmode`, `ex_hmode`, `ex_vsync`, the on and off functions, `ex_dmamod`, `ex_sprdma`, `ex_setrcr`, `ex_setred`, `ex_setwrt` | Done |
| Math: `ex_binbcd`, `ex_bcdbin`, `ex_rnd`, `ma_mul8u`, `ma_mul8s`, `ma_mul16u`, `ma_mul16s`, `ma_div16u`, `ma_div16s`, `ma_div8u`, `ma_sqrt` | Done |
| `ex_getver`, `ex_memopen`, `ex_joysns` (joypads are read at each vertical blank) | Done |
| ADPCM (`ad_*`), backup RAM (`bm_*`), `cd_subrd`, `cd_pcmrd`, `ex_getfnt`, `ex_satclr`, `ex_sprput`, `ex_setdma`, `ex_colorcmd`, `psg_bios`, `grp_bios`, `ma_sin`, `ma_cos`, `ma_atni` | Not done. The function returns error `$20` with the carry flag set. |

A program for a real System Card can use all of the functions. Before you
use a function that is "Not done", test the program on a real System Card
or in an emulator with a System Card ROM that you own.

## Tests

[`tests/pce-cd/run-tests.sh`](../tests/pce-cd/run-tests.sh) builds the
programs in `tests/pce-cd/` as CD images and starts each one in MAME with
the open card:

    PREFIX=/path/to/toolchain tests/pce-cd/run-tests.sh

Each test writes `TestPass` or `TestFail` to `$3F00`. On a failure, the
byte at `$3F08` is the number of the check that failed.
[`check.lua`](../tests/pce-cd/check.lua) reads these bytes after 300
frames. The `cd-audio` test gets a 4 second audio track that the script
makes with Python.

- `cd-bios.c` (18 checks): the version, the table of contents, reads into
  RAM, banks and video RAM, the Super CD RAM, the math functions, the
  vertical blank hook and the drive status.
- `cd-audio.c` (6 checks): the table of contents with an audio track,
  play, the Subcode Q data and pause.

## Examples

- `examples/pce-cd/vsync-colors.c` changes the screen color on each frame.
- `examples/pce-cd/cd-player.c` plays the first audio track of its disc.

## Limits

- The SDK cannot include a vendor System Card ROM or a vendor sector 0.
  Tests use the open card. The open card does not do all of the BIOS
  functions (refer to the table above).
- The open card does not show a title screen and does not load the
  graphics or the ADPCM data that the boot sector can give.
- The vector numbers of the vertical and horizontal blank hooks
  (`PCE_CDB_ID_VBLANK` is 4, `PCE_CDB_ID_HBLANK` is 5) come from the
  public descriptions of the BIOS. We did not compare them with a real
  System Card.
- We did not test the discs on real hardware or with a vendor System Card.
