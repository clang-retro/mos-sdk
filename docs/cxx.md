# C++ and libc++

The SDK has the C++ standard library of LLVM, libc++, with libc++abi. Use
C++26 with `-std=c++2c`. clang++ links `-lc++ -lc++abi` automatically.

    mos-sim-clang++ -std=c++2c -Os hello.cc -o hello && mos-sim hello

This page tells which parts of the library work on the 6502, what they
cost in program size, and how the SDK builds the library.

## What works

| Part | Status |
|---|---|
| Containers: `vector`, `string`, `array`, `deque`, `list`, `map`, `set`, `unordered_map`, `flat_map`, `span`, `mdspan`, `bitset` | Yes |
| Algorithms and ranges, with the C++26 views (`views::concat`, `views::indices`) | Yes |
| `std::format`, `std::print` and `std::println` with integers, characters, strings, `bool`, pointers, ranges, tuples and your own formatters | Yes. Refer to [the cost of std::format](cxx-details.md#the-cost-of-stdformat) |
| `std::format` with `float` and `double` | Yes. A program that formats a floating-point value is about 56 KB at `-Oz` |
| `std::to_chars` with `float` and `double`, all formats and precisions | Yes, about 7 KB |
| Coroutines (`<coroutine>`), with symmetric transfer of any depth | Yes |
| `<atomic>`: `atomic` of 1, 2, 4 and 8 bytes, `atomic_flag`, `atomic_ref`, fences | Yes. Refer to [atomic operations](cxx-details.md#atomic-operations) |
| `expected`, `optional`, `variant`, `any`, `function`, `function_ref`, `move_only_function` | Yes |
| `unique_ptr`, `shared_ptr` | Yes |
| RTTI: `dynamic_cast` and `typeid` | Yes |
| `<random>`, with `random_device` | Yes. `random_device` is not cryptographic |
| `<numeric>` with the C++26 saturation arithmetic (`saturating_add` and the others) | Yes |
| `chrono::steady_clock` | Yes. It counts with `clock()` |
| `chrono::system_clock::now` | On platforms where `timespec_get` gives the time, and in `mos-sim`. On the others it stops the program |
| Exceptions (`throw`, `try`) | No. Refer to [what cannot be done](#what-cannot-be-done) |
| Threads, `mutex`, `semaphore`, `latch`, `barrier`, `stop_token` | No |
| Streams (`iostream`, `sstream`, `fstream`), `locale` and `regex` | No. Use `std::print` or `printf` |
| `filesystem`, the time zone database | No |

When the library must throw an exception, it writes a message to
`stderr` and calls `abort`. For example, `std::vector::at` with an
incorrect index stops the program.

## What cannot be done

| Part | Reason |
|---|---|
| Exceptions | The 6502 has no unwinder. The MOS backend does not make the `invoke` and `landingpad` code that exceptions need, and libunwind has no 6502 port. This is a large project of its own. clang uses `-fno-exceptions` for the 6502 |
| Threads and the parts that wait for a thread | The 6502 has one thread, and the platforms have no scheduler |
| Streams, `locale` and `regex` | They need the C library locale functions (`locale_t`), which the SDK does not have. The classic locale also links all its facets, which is much more than 64 KiB |
| `filesystem` and the time zone database | The platforms have no POSIX file system and no time zone data |
| Unicode in `std::format` | The 6502 computers use their own character sets (PETSCII, ATASCII), not UTF-8. The Unicode tables also cost much memory |
| C++ tests at `-O0` and `-O2` | Programs with `std::format` do not fit in 64 KiB at these levels |
| `std::format` of a floating-point value at `-Os` with other large code | The formatting code is about 50 KB. Use `-Oz`, `std::to_chars` or `printf` |
| Atomic operations that are safe from an NMI | The 6502 cannot mask a non-maskable interrupt. Do not share atomic variables with an NMI handler |
| `system_clock` on platforms with no clock | The platform has no calendar time. `system_clock::now` stops the program |

## More information

[cxx-details.md](cxx-details.md) tells the cost of `std::format`, how
atomic operations, clocks and `random_device` work, how the SDK finds and
builds libc++, and the tests.
