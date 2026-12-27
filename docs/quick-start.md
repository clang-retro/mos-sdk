# Quick start

1. Build the SDK with the clang-retro compiler:

        PREFIX=/path/to/toolchain LLVM_SRC=/path/to/clang-retro/llvm ./build-sdk.sh

2. Compile a program for the Commodore 64:

        mos-c64-clang -Os hello.c -o hello.prg

3. Compile a C++ program and run it in the 6502 simulator:

        mos-sim-clang++ -std=c++2c -Os hello.cc -o hello && mos-sim hello

Each platform has its own driver, `mos-PLATFORM-clang`. For the list of
platforms, refer to [the llvm-mos SDK README](../README.llvm-mos-sdk.md).
