#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Measure the completeness of the 6502 SDK C library.

The reference is the ISO C11 hosted library (ISO/IEC 9899:2011, clause 7
and annex B). The script counts the functions and the function-like macros
of each standard header. It does not count the optional parts (complex.h,
threads.h, stdatomic.h, annex K) or the headers that clang supplies
(stdarg.h, stddef.h, stdint.h and the other freestanding headers).

An identifier is "declared" when the SDK header (or an SDK header that it
includes) declares it or defines it as a macro. An identifier is
"implemented" when it is declared and the common sources (all platforms)
define it, or when the header defines it as a macro. The percentage is the
number of implemented identifiers divided by the number of identifiers in
the reference.

Usage: tools/completeness.py [--markdown]
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INCLUDE = os.path.join(ROOT, "mos-platform", "common", "include")
PLATFORM = os.path.join(ROOT, "mos-platform")
COMMON = os.path.join(PLATFORM, "common")


def _math():
    """Return the C11 math.h identifiers, with the f and l variants."""
    base = """acos asin atan atan2 cos sin tan acosh asinh atanh cosh sinh tanh
    exp exp2 expm1 frexp ilogb ldexp log log10 log1p log2 logb modf scalbn
    scalbln cbrt fabs hypot pow sqrt erf erfc lgamma tgamma ceil floor
    nearbyint rint lrint llrint round lround llround trunc fmod remainder
    remquo copysign nan nextafter nexttoward fdim fmax fmin fma""".split()
    names = []
    for b in base:
        names += [b, b + "f", b + "l"]
    names += """fpclassify isfinite isinf isnan isnormal signbit isgreater
    isgreaterequal isless islessequal islessgreater isunordered""".split()
    return names


# The reference: ISO C11 annex B, one entry for each header.
REFERENCE = {
    "assert.h": "assert static_assert",
    "ctype.h": """isalnum isalpha isblank iscntrl isdigit isgraph islower
        isprint ispunct isspace isupper isxdigit tolower toupper""",
    "errno.h": "errno",
    "fenv.h": """feclearexcept fegetexceptflag feraiseexcept fesetexceptflag
        fetestexcept fegetround fesetround fegetenv feholdexcept fesetenv
        feupdateenv""",
    "inttypes.h": "imaxabs imaxdiv strtoimax strtoumax wcstoimax wcstoumax",
    "locale.h": "setlocale localeconv",
    "math.h": " ".join(_math()),
    "setjmp.h": "setjmp longjmp",
    "signal.h": "signal raise",
    "stdio.h": """remove rename tmpfile tmpnam fclose fflush fopen freopen
        setbuf setvbuf fprintf fscanf printf scanf snprintf sprintf sscanf
        vfprintf vfscanf vprintf vscanf vsnprintf vsprintf vsscanf fgetc
        fgets fputc fputs getc getchar putc putchar puts ungetc fread fwrite
        fgetpos fseek fsetpos ftell rewind clearerr feof ferror perror""",
    "stdlib.h": """atof atoi atol atoll strtod strtof strtold strtol strtoll
        strtoul strtoull rand srand aligned_alloc calloc free malloc realloc
        abort atexit at_quick_exit exit _Exit getenv quick_exit system
        bsearch qsort abs labs llabs div ldiv lldiv mblen mbtowc wctomb
        mbstowcs wcstombs""",
    "string.h": """memcpy memmove strcpy strncpy strcat strncat memcmp strcmp
        strcoll strncmp strxfrm memchr strchr strcspn strpbrk strrchr strspn
        strstr strtok memset strerror strlen""",
    "time.h": """clock difftime mktime time timespec_get asctime ctime gmtime
        localtime strftime""",
    "uchar.h": "mbrtoc16 c16rtomb mbrtoc32 c32rtomb",
    "wchar.h": """fwprintf fwscanf swprintf swscanf vfwprintf vfwscanf
        vswprintf vswscanf vwprintf vwscanf wprintf wscanf fgetwc fgetws
        fputwc fputws fwide getwc getwchar putwc putwchar ungetwc wcstod
        wcstof wcstold wcstol wcstoll wcstoul wcstoull wcscpy wcsncpy wmemcpy
        wmemmove wcscat wcsncat wcscmp wcscoll wcsncmp wcsxfrm wmemcmp wcschr
        wcscspn wcspbrk wcsrchr wcsspn wcsstr wcstok wmemchr wcslen wmemset
        wcsftime btowc wctob mbsinit mbrlen mbrtowc wcrtomb mbsrtowcs
        wcsrtombs""",
    "wctype.h": """iswalnum iswalpha iswblank iswcntrl iswdigit iswgraph
        iswlower iswprint iswpunct iswspace iswupper iswxdigit iswctype
        wctype towlower towupper towctrans wctrans""",
}

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
SRC_EXT = (".c", ".cc", ".cpp", ".s", ".S", ".inc", ".h")


def read(path):
    """Return the text of the file at PATH, or an empty string."""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            return f.read()
    except OSError:
        return ""


def header_text(name, seen=None):
    """Return the text of SDK header NAME and of the SDK headers it includes."""
    seen = set() if seen is None else seen
    if name in seen:
        return ""
    seen.add(name)
    text = read(os.path.join(INCLUDE, name))
    for inc in INCLUDE_RE.findall(text):
        text += "\n" + header_text(inc, seen)
    return text


OBJ_MACRO_RE = re.compile(r"^\s*#\s*define\s+(\w+)\s+(\w+)\s*$", re.M)
FN_MACRO_RE = re.compile(
    r"^\s*#\s*define\s+(\w+)\((\w+)\)((?:[^\n]*\\\n)*[^\n]*)$", re.M)


def local_macros(d):
    """Return the simple macros of the headers in directory D.

    The result is (renames, functions). RENAMES maps an object-like macro
    to the identifier that it expands to (for example sin64 to sin).
    FUNCTIONS maps a one-parameter function-like macro to its body (for
    example _MATH_ALIAS_d_d, which defines the long double function, or
    _NAME_64, which expands to its argument).
    """
    renames, functions = {}, {}
    for f in sorted(os.listdir(d)):
        if f.endswith(".h"):
            text = read(os.path.join(d, f))
            renames.update(OBJ_MACRO_RE.findall(text))
            for name, param, body in FN_MACRO_RE.findall(text):
                if "##" in body or body.strip() == param:
                    functions[name] = (param,
                                       body.replace("\\\n", " ").strip())
    return renames, functions


def expand(text, macros):
    """Return TEXT without comments and with the simple macros of
    local_macros() expanded."""
    renames, functions = macros
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    for name, (param, body) in functions.items():
        def sub(m, param=param, body=body):
            arg = m.group(1)
            out = re.sub(r"\b%s\s*##\s*" % param, arg, body)
            out = re.sub(r"\b%s\b" % param, arg, out)
            return out if out == arg else "\n" + out + "\n"
        text = re.sub(r"\b%s\((\w+)\)" % name, sub, text)
    if renames:
        text = re.sub(r"\b(\w+)\b",
                      lambda m: renames.get(m.group(1), m.group(1)), text)
    return text


def source_texts(top, skip=()):
    """Return a list of (path, text) for the source files below TOP.

    Each text has the simple macros of the headers in its directory
    expanded (see local_macros()).
    """
    out = []
    for d, dirs, files in os.walk(top):
        dirs[:] = [x for x in dirs if os.path.join(d, x) not in skip]
        macros = local_macros(d)
        for f in sorted(files):
            if f.endswith(SRC_EXT):
                p = os.path.join(d, f)
                out.append((p, expand(read(p), macros)))
    return out


def is_macro(name, text):
    """Return True when TEXT defines NAME as a macro."""
    return re.search(r"^\s*#\s*define\s+%s\b" % re.escape(name), text, re.M) is not None


def is_declared(name, text):
    """Return True when TEXT declares NAME or defines it as a macro."""
    if is_macro(name, text):
        return True
    return re.search(r"[\s\*]%s\s*\(" % re.escape(name), text) is not None


def is_defined(name, sources):
    """Return True when one of SOURCES defines the function NAME."""
    n = re.escape(name)
    asm = re.compile(r"^\s*(%s\s*:|\.globa?l\s+%s\b|\.set\s+%s\b)" % (n, n, n), re.M)
    c_def = re.compile(r"^[ \t]*(?:[A-Za-z_][^;#\n]*?\b)?%s\s*\(([^;{]*?)\)\s*(noexcept\s*)?\{" % n, re.M | re.S)
    alias = re.compile(r"\b%s\b[^;]*__attribute__\s*\(\(\s*alias" % n)
    for path, text in sources:
        if path.endswith((".s", ".S", ".inc")):
            if asm.search(text):
                return True
        elif c_def.search(text) or alias.search(text):
            return True
    return False


def measure():
    """Return a list of (header, total, declared, implemented, missing)."""
    common = source_texts(os.path.join(COMMON, "c")) + \
        source_texts(os.path.join(COMMON, "crt")) + \
        source_texts(os.path.join(COMMON, "crt0"))
    rows = []
    for hdr, names in REFERENCE.items():
        names = names.split()
        text = header_text(hdr)
        decl = [n for n in names if is_declared(n, text)]
        impl = [n for n in decl
                if is_macro(n, text) or is_defined(n, common)
                or is_defined(n, [("hdr", text)])]
        missing = [n for n in names if n not in impl]
        rows.append((hdr, len(names), len(decl), len(impl), missing))
    return rows


def main():
    """Print the result as plain text or, with --markdown, as a table."""
    rows = measure()
    total = sum(r[1] for r in rows)
    decl = sum(r[2] for r in rows)
    impl = sum(r[3] for r in rows)
    pct = 100.0 * impl / total
    if "--markdown" in sys.argv:
        print("| Header | Reference | Declared | Implemented | Percent |")
        print("|---|--:|--:|--:|--:|")
        for h, t, d, i, _ in rows:
            print("| `%s` | %d | %d | %d | %d%% |" % (h, t, d, i, round(100.0 * i / t)))
        print("| **Total** | **%d** | **%d** | **%d** | **%d%%** |" % (total, decl, impl, round(pct)))
    else:
        for h, t, d, i, miss in rows:
            print("%-11s %3d/%3d declared %3d  missing: %s" % (h, i, t, d, " ".join(miss)))
        print("TOTAL %d/%d implemented (%d declared): %d%%" % (impl, total, decl, round(pct)))


if __name__ == "__main__":
    main()
