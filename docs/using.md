# Using the SDK

    mos-c64-clang -Os hello.c -o hello.prg
    mos-nes-nrom-clang -Os game.c -o game.nes
    mos-sim-clang -Os test.c -o test && mos-sim test

`clang --target=mos` without a platform compiles 6502 code with no C
library. `-mcpu=mos65c02` (and `mosw65816`, `mos65ce02`, `moshuc6280`,
`mosspc700` and the others) selects another member of the family; each
platform's `.cfg` sets its own.

Programs are compiled with link-time optimization by default (`-flto`, in
`mos-common.cfg`): the whole program is optimized together, which suits
the 6502 and programs under 64 KiB.
