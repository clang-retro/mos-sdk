# C++ and libc++: details

This page continues [cxx.md](cxx.md).

## The cost of std::format

The 6502 has 64 KiB of memory for code and data. Many platforms have less
for the program. The table gives the size of some programs (code and
read-only data) for the simulator at `-Os`, and at `-Oz` where the table
says so.

| Program | Size |
|---|--:|
| `puts("hi")` | 0.1 KB |
| `std::vector`, `push_back` and `std::ranges::sort`, with `printf` | 10 KB |
| A view pipeline (`iota`, `filter`, `transform`), with `printf` | 5 KB |
| `std::unordered_map<std::string, int>`, with `printf` | 18 KB |
| `std::println("hello {}", 42)` | 33 KB |
| `std::to_chars` of a `double`, with `puts` | 7 KB |
| `std::println("{}", 1.5f)` | 60 KB, 56 KB at `-Oz` |
| `std::println("{}", 1.5)` | 61 KB, 56 KB at `-Oz` |

`std::format` decides at run time how to write each value. Thus a program
that uses it contains the code for all integer types, all bases, fill,
alignment and width. Each range or tuple type that a program formats adds
3 to 7 KB. Use `printf` when the memory is small.

libc++ for the 6502 has these changes to make `std::format` smaller:

- A floating-point argument is kept as a handle, as for a type of your
  own. Thus only a program that formats a floating-point value contains
  the floating-point formatting code.
- Integers go to text with one loop for all bases. The unrolled
  conversions for each base are larger.
- Unicode support is off. `std::format` counts one byte as one column.
  The 6502 computers use their own character sets, not UTF-8.
- The messages before `abort` do not use `printf`.
- Floating-point values go to text with exact big-integer arithmetic,
  not with the Ryu tables. Ryu needs more than 64 KiB of tables for a
  given precision, and 10 KB for the shortest form. The big-integer code
  is less than 7 KB. The result is the same as from Ryu, but slower.
- The `general` format with a precision makes the scientific form first,
  and does not use the table of limits.
- `mulh` of 64 bits uses four 32-bit multiplications. This makes the
  64-bit code much smaller.

## Atomic operations

The 6502 has no atomic instructions. The MOS backend makes each atomic
operation as follows:

- A load or a store of one byte is one instruction. It is atomic as it
  is.
- Other operations save the processor status, disable the interrupts
  (`php`, `pla`, `sei`), do the operation, and then restore the status
  (`pha`, `plp`). Thus an IRQ cannot interrupt the operation.
- A fence prevents the compiler from moving memory accesses across it.

All sizes up to 8 bytes are lock-free. An NMI can interrupt an atomic
operation, because the 6502 cannot mask it.

## Clocks and random_device

- `steady_clock` uses `timespec_get` with `TIME_MONOTONIC`. The SDK
  counts this time with `clock()`. Its precision is that of
  `CLOCKS_PER_SEC` on the platform.
- `system_clock` uses `timespec_get` with `TIME_UTC`. `mos-sim` gives the
  time of the host through its `$FFF4` register. Refer to
  [testing.md](testing.md).
- `random_device` uses `getentropy` from `<sys/random.h>`. The SDK mixes
  the clock and the time with a xorshift generator. The values are
  different on each run where the clock changes, but they are not
  cryptographic.

## Coroutines

Symmetric transfer (`await_suspend` that returns a
`coroutine_handle`) is a tail call. The MOS backend makes a `musttail`
call a jump after the epilogue when all arguments are in zero-page
registers. Thus a chain of transfers of any length uses no hardware
stack.

## Exceptions are off

clang uses `-fno-exceptions` for the 6502 by default. libc++ and
libc++abi are built without exceptions. A program that uses `throw` or
`try` does not link, because the 6502 has no unwinder.

## How the SDK finds libc++

- `mos-common.cfg` gives the libc++ headers with
  `-stdlib++-isystem <CFGDIR>/../mos-platform/common/include/c++/v1`.
  clang uses them for C++ only. `-nostdinc++` removes them.
- The `.cfg` file of each platform gives the C headers with `-idirafter`.
  Thus the C headers come after the libc++ headers and the headers of
  clang. libc++ includes the C headers through its own headers with
  `#include_next`, so this order is necessary.
- clang++ adds `-lc++ -lc++abi` to the link before the C library.
  `-nostdlib++`, `-nodefaultlibs` and `-nostdlib` remove them.
- With `--sysroot` and no SDK `.cfg` file, clang uses
  `SYSROOT/include/c++/v1` and `SYSROOT/include`.

## The C++ runtime

libc++abi is the C++ runtime: `operator new` and `operator delete`, RTTI,
the guards of static variables, `std::terminate` and the pure virtual
handler. The C library has only `__cxa_atexit`, which C programs use too.
`operator new` stops the program when there is no memory.

The heap of the SDK is 4 KiB by default. Call `__set_heap_limit` to make
it larger. `std::deque` uses blocks of 512 bytes on the 6502, not 4 KiB.

## How the SDK builds libc++

[`cmake/libcxx.cmake`](../cmake/libcxx.cmake) builds libc++ and libc++abi
from the LLVM source tree that `LLVM_MOS_LIBCXX_SOURCE` gives
(`build-sdk.sh` gives `LLVM_SRC`). It builds them once, with the common
platform, as LLVM bitcode, as the C library. Link-time optimization then
compiles them together with the program for each platform and CPU.

The build needs these directories of the LLVM source tree: `runtimes`,
`libcxx`, `libcxxabi`, `cmake`, `llvm/cmake`, and `libc/shared`,
`libc/src/__support`, `libc/hdr` and `libc/include` (libc++ uses them for
`from_chars`).

The configuration:

| Option | Value |
|---|---|
| Exceptions | Off |
| RTTI | On |
| Monotonic clock, random device | On |
| Threads, file system, time zone database | Off |
| Localization | Off |
| Unicode | Off |
| Wide characters | On |
| `std::deque` block | 512 bytes (`_LIBCPP_ABI_USE_SMALL_DEQUE_BLOCK_SIZE`) |

## Tests

The `tests/cxx26-*.cc` programs use C++26 and libc++: `std::format`,
ranges, range algorithms, language features, containers, coroutines,
atomic operations, clocks, `random_device` and floating-point text.
They run in `mos-sim` at `-Os` only (the floating-point `std::format` test
at `-Oz`), because at `-O0` and `-O2` they do not fit in 64 KiB. Their `.out` files come from the same programs,
compiled for the host with libc++ from the same LLVM commit. Refer to
[testing.md](testing.md).
