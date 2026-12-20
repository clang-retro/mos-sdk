# mos-sdk

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: 6502](https://clang-retro.github.io/assets/brand/badges/mos.svg)](https://github.com/clang-retro/mos-sdk)

The 6502 SDK lets you make programs for 6502 computers and consoles with
clang from [clang-retro/llvm](https://github.com/clang-retro/llvm). The
MOS backend of clang comes from [llvm-mos](https://llvm-mos.org). The SDK
is the [llvm-mos SDK](https://github.com/llvm-mos/llvm-mos-sdk) with the
build script, tests and CI of clang-retro. It supports more than 30
platforms, for example the Apple II, the Atari 8-bit computers, the
Commodore 64 and the NES. It has the C++26 standard library (libc++),
without exceptions.

Completeness: 100% ([details](docs/completeness.md))

## Quick start

    PREFIX=/path/to/toolchain LLVM_SRC=/path/to/clang-retro/llvm ./build-sdk.sh
    mos-c64-clang -Os hello.c -o hello.prg
    mos-sim-clang++ -std=c++2c -Os hello.cc -o hello && mos-sim hello

## Documentation

Refer to [docs/index.md](docs/index.md). For the list of platforms, refer
to [README.llvm-mos-sdk.md](README.llvm-mos-sdk.md).

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project. The parts from the llvm-mos SDK are by the
llvm-mos authors. Refer to [docs/license.md](docs/license.md).
