# Completeness

The completeness of the SDK is **79%**. This page tells you how to
measure it and gives the result for each part.

## Reference

The 6502 platforms have no vendor C SDK. Thus, the reference is the
ISO C11 hosted C library (ISO/IEC 9899:2011, clause 7 and annex B). All
platforms of the SDK use the same C library in `mos-platform/common`.

The reference contains the functions and the function-like macros of
each standard header. These parts are not in the reference:

- The optional parts of C11: `complex.h`, `threads.h`,
  `stdatomic.h` and annex K (the `_s` functions).
- `tgmath.h`, because it needs `complex.h`.
- The headers that clang supplies: `float.h`, `iso646.h`,
  `limits.h`, `stdalign.h`, `stdarg.h`, `stdbool.h`, `stddef.h`,
  `stdint.h` and `stdnoreturn.h`.
- Types, objects and constant macros (for example `FILE` and `EOF`).

The `math.h` part has each function three times: for `double`, for
`float` (suffix `f`) and for `long double` (suffix `l`). The
reference has 420 identifiers.

## Method

The script [`tools/completeness.py`](../tools/completeness.py) does the
measurement. It does not need a compiler. Do this command:

    tools/completeness.py

To get the table below, do this command:

    tools/completeness.py --markdown

The script does these steps for each identifier of the reference:

1. It reads the SDK header (in `mos-platform/common/include`) and the
   SDK headers that it includes.
2. The identifier is **declared** if the header declares it or defines
   it as a macro.
3. The identifier is **implemented** if it is declared, and the common
   sources (`common/c`, `common/crt` and `common/crt0`) define it.
   A macro in the header is also implemented. Before the script examines
   a source file, it expands the simple macros of the headers in the
   directory of the file. For example, in `common/c/math`, `sin64` is
   `sin`, and `_MATH_ALIAS_d_d(sin)` defines `sinl`.

Completeness = implemented identifiers / identifiers in the reference.

## Result

| Header | Reference | Declared | Implemented | Percent |
|---|--:|--:|--:|--:|
| `assert.h` | 2 | 2 | 2 | 100% |
| `ctype.h` | 14 | 14 | 14 | 100% |
| `errno.h` | 1 | 1 | 1 | 100% |
| `fenv.h` | 11 | 11 | 11 | 100% |
| `inttypes.h` | 6 | 4 | 4 | 67% |
| `locale.h` | 2 | 2 | 2 | 100% |
| `math.h` | 183 | 183 | 183 | 100% |
| `setjmp.h` | 2 | 2 | 2 | 100% |
| `signal.h` | 2 | 2 | 2 | 100% |
| `stdio.h` | 45 | 45 | 45 | 100% |
| `stdlib.h` | 39 | 34 | 34 | 87% |
| `string.h` | 22 | 22 | 22 | 100% |
| `time.h` | 10 | 10 | 10 | 100% |
| `uchar.h` | 4 | 0 | 0 | 0% |
| `wchar.h` | 59 | 0 | 0 | 0% |
| `wctype.h` | 18 | 0 | 0 | 0% |
| **Total** | **420** | **332** | **332** | **79%** |

## Missing parts

- `wchar.h`, `wctype.h` and `uchar.h`: the wide and multibyte character
  functions are missing.
- `stdlib.h`: the multibyte functions (`mblen`, `mbtowc`, `wctomb`,
  `mbstowcs`, `wcstombs`) are missing.
- `inttypes.h`: `wcstoimax` and `wcstoumax` are missing.

These parts have limits:

- `locale.h`: only the "C" locale is available.
- `fenv.h`: only the `FE_TONEAREST` rounding mode is available, and the
  arithmetic raises no exceptions.
- `time.h`: the times are UTC. `clock`, `time` and `timespec_get` report
  an error (-1 or 0) on a platform without a clock. The Neo6502 has
  `clock`. The Picocomputer 6502 has `clock` and `time`.
- `math.h`: refer to [math.md](math.md) for the accuracy and the speed.

## Limits of the method

- The script finds definitions with regular expressions. It does not
  compile the sources. It does not examine if a function is correct.
  The [tests](testing.md) do that.
- The C++ library and the platform libraries (for example `neslib`,
  `c64.h` and `cbm.h`) are not in the reference.
- When the SDK changes, do the script again and update the percentage
  in this page and in the [README](../README.md).
