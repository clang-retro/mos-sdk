# Building the SDK

[`build-sdk.sh`](../build-sdk.sh) builds compiler-rt's builtins for
`mos-unknown-unknown`, then the SDK and libc++, and installs them into
the toolchain:

    PREFIX=/path/to/toolchain LLVM_SRC=/path/to/clang-retro/llvm ./build-sdk.sh

`PREFIX/bin` must hold a clang with the MOS target, lld, llvm-ar, llvm-nm
and llvm-ranlib (the clang-retro packages and the llvm-prebuilt release have
them). The SDK goes into `PREFIX` itself, because clang reads a
`mos-PLATFORM.cfg` from the directory it runs from: `PREFIX/bin` gets the
drivers and the `.cfg` files, `PREFIX/mos-platform` the headers and
libraries. `LLVM_SRC` must have `compiler-rt`, and the directories that
libc++ needs (refer to [cxx-details.md](cxx-details.md#how-the-sdk-builds-libc)).
`EXAMPLES=ON` also builds every platform's examples. It needs
cmake, ninja and a host C and C++ compiler (for `mos-sim` and the other
host utilities).
