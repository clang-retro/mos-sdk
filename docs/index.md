# 6502 SDK documentation

The SDK is the [llvm-mos SDK](https://github.com/llvm-mos/llvm-mos-sdk),
imported from upstream commit `555253f` (October 28 2026). clang-retro
adds a build script, tests and CI.

## Contents of the SDK

It has, for each platform:

- the C library, startup code and linker scripts;
- the C++ standard library (libc++ and libc++abi, C++26, without
  exceptions, threads and streams); refer to [cxx.md](cxx.md);
- a `mos-PLATFORM-clang` driver (and `clang++`, `clang-cpp`) with the
  platform's `.cfg` file;
- examples (in `examples/`).

and `mos-sim`, a 6502 simulator for running programs in tests.

The platforms are the Apple II (ProDOS), Atari 2600, 5200, 8-bit (DOS and
cartridges) and Lynx, Ben Eater's breadboard 6502, the Commander X16,
Commodore 64, 128, PET and VIC-20, GEOS, the MEGA65, CP/M-65, the Dodo,
the NES (NROM, CNROM, UNROM, UNROM-512, GTROM, MMC1, MMC3, Action 53, Famicom
Disk System), the Ohio Scientific Challenger 1P, the Neo6502, the
Picocomputer 6502, the PC Engine (HuCard and CD), the RPC/8e, the
Supervision and the simulator. See
[README.llvm-mos-sdk.md](../README.llvm-mos-sdk.md) for the full list with
the variants of each, and the llvm-mos
[wiki](https://llvm-mos.org/wiki/Welcome) for the C ABI, the zero page,
inline assembly and the attributes (`__zeropage`, `leaf`, `interrupt` and
others).

## Pages

- [Using the SDK](using.md)
- [Building the SDK](building.md)
- [Tests](testing.md)
- [PC Engine CD](pce-cd.md)
- [Completeness](completeness.md)
- [C++ and libc++](cxx.md) and [details](cxx-details.md)
- [Math library](math.md)
- [Wide characters](wchar.md)
- [Licenses](license.md)
