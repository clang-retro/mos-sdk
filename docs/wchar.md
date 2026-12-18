# Wide characters

The C library has all of `wchar.h`, `wctype.h` and `uchar.h`, and the
multibyte functions of `stdlib.h` (`mblen`, `mbtowc`, `wctomb`,
`mbstowcs` and `wcstombs`). This page gives the encoding, the limits and
the cost in program size.

## Types

| Type | Size | Range |
|---|--:|---|
| `wchar_t` | 4 bytes | 0 to 4294967295 (unsigned) |
| `wint_t` | 4 bytes | signed; `WEOF` is -1 |
| `char16_t` | 2 bytes | 0 to 65535 |
| `char32_t` | 4 bytes | 0 to 4294967295 |
| `mbstate_t` | 4 bytes | always the initial state |

## Encoding

Only the "C" locale is available. Its multibyte encoding uses one byte
for each character: the byte B is the wide character B (0 to 255).
`MB_CUR_MAX` is 1. The encoding has no shift states.

The 6502 computers use their own character sets (for example PETSCII
and ATASCII), not Unicode. This encoding keeps all bytes as they are:
a conversion from bytes to wide characters and back gives the same
bytes. A wide string can hold any value, but a conversion to bytes
works only for the values 0 to 255:

- `wcrtomb`, `wctomb`, `wcsrtombs`, `wcstombs`, `c16rtomb` and
  `c32rtomb` fail with `EILSEQ` for a wide character above 255.
- `wctob` gives `EOF` for a wide character above 255.
- `printf` with `%lc` or `%ls`, and `fputwc` or `wprintf` to a stream,
  fail with `EILSEQ` for a wide character above 255.
- `swprintf` and `swscanf` work on wide strings. They keep all values.

## Character classes

`wctype.h` agrees with `ctype.h`. The classes and the case mappings apply
to the ASCII characters (0 to 127) only. All other wide characters are
in no class, and `towlower` and `towupper` do not change them.
`wctype` and `wctrans` accept the twelve class names of C11 and
"tolower" and "toupper".

## Formatted input and output

The `wprintf` and `wscanf` families use the same code as the `printf` and
`scanf` families: C++ templates on the character type. Thus they have
the same conversions and the same limits. For example, `wscanf` reads no
floating-point numbers, because `scanf` does not.

Both families have the length modifier `l` for `%c`, `%s` and `%[`:

- `printf("%ls", L"text")` writes a wide string as bytes.
- `scanf("%ls", buf)` reads bytes into a `wchar_t` buffer.
- `wprintf(L"%s", "text")` writes a byte string as wide characters.

`wcstod`, `wcstof`, `wcstold` and `wcstol` and the other integer
conversions also use the templates of their byte versions.

## Streams

`fwide` sets and gets the orientation of a stream. With the full stdio
(a program that uses `fopen`), each stream keeps its orientation. A byte
function on a wide-oriented stream fails, and a wide function on a
byte-oriented stream fails.

With the minimal stdio (only `stdin`, `stdout` and `stderr`), only
`fwide` and the wide functions set the orientation. The byte functions do
not set it.

## Program size

The wide functions are in their own files, so a program that does not
use them does not get them. Support for `%lc`, `%ls` and `%l[` adds to
`printf` and `scanf`, because the format is known only at run time:

| Program (`-Os`, `mos-sim`) | Before | After |
|---|--:|--:|
| `printf` with `%d`, `%s` and `%x` | 4134 bytes | 4579 bytes |
| `sscanf` and `printf` | 8859 bytes | 9811 bytes |

## Tests

`tests/wchar.c`, `tests/wchar-num.c`, `tests/wchar-format.c` and
`tests/wchar-stream.c` test the wide character functions. Refer to
[testing.md](testing.md).
