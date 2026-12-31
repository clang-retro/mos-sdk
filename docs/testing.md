# Tests

[`tests/run-tests.sh`](../tests/run-tests.sh) builds the programs in `tests/`
(integer arithmetic at every width, calls and the ABI, the C library,
software floating point, `<math.h>`, `strtod`, `<time.h>`, `<locale.h>`,
the wide character functions, C++, and C++26 with libc++) with
`mos-sim-clang` at `-Os`, `-O0` and `-O2`, runs them in `mos-sim` and
compares their output with the `.out` files, which come from the same
programs compiled for the host:

    PREFIX=/path/to/toolchain tests/run-tests.sh

A test can give more compiler flags in a `// flags:` line, and the only
optimization levels it runs at in a `// levels:` line, in place of
`OPTS`. The C++26 tests
(`tests/cxx26-*.cc`) use `-std=c++2c` and run at `-Os` only (the
floating-point `std::format` test at `-Oz`): at `-O0` and `-O2` they do not
fit in 64 KiB. Refer to [cxx.md](cxx.md).

`mos-sim` gives the time of the host to the program. A write to `$FFF4`
latches the time in seconds since 1970 (8 bytes). Each read of `$FFF4`
then gives the next byte, the low byte first. The `time` function of the
`sim` platform uses this register. Thus `system_clock` gives the real
time in the tests.

The math tests (`tests/math-*.c`) are small programs, because each must
fit in 64 KiB. [`tools/math-check.py`](../tools/math-check.py) is a longer
test of the accuracy and the speed of the math library. It does not run
in CI. Refer to [math.md](math.md).

[`tests/torture/run-torture.py`](../tests/torture/run-torture.py) runs the
GCC C torture `execute` tests (about 1,500 programs that check their own
results) from llvm-mos's fork of
[llvm-test-suite](https://github.com/llvm-mos/llvm-test-suite) the same
way:

    PREFIX=... TORTURE_SRC=.../SingleSource/Regression/C/gcc-c-torture/execute \
      tests/torture/run-torture.py -Os -O0

`tests/torture/xfail-LEVEL.txt` lists the tests expected to fail: the ones
the 6502 cannot run (32-bit `int`, deep stacks, GCC's nested functions,
x86 assembly) and the few that fail with stock llvm-mos as well. With
clang-retro/llvm, 1359 of 1514 pass at `-Os` and 1354 at `-O0`. The math
library makes two more tests pass than with stock llvm-mos.

[`tests/pce-cd/run-tests.sh`](../tests/pce-cd/run-tests.sh) starts the
PC Engine CD tests in MAME with the open System Card of the SDK. Refer to
[pce-cd.md](pce-cd.md#tests).

The [CI](../.github/workflows/check.yml) builds the SDK with every platform's
examples, and runs both, once clang-retro/llvm's llvm-prebuilt release has
the MOS target.
