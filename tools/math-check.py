#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Measure the accuracy and the speed of the 6502 math library.

For each function, the script makes a program with N inputs, builds it with
mos-sim-clang, runs it in mos-sim and compares each result with the result
of the host C library (glibc). It prints the largest error in ULP (units in
the last place), the number of results with an error of more than 1 ULP,
and the mean number of 6502 cycles for each call.

This is a long test. It is not part of CI. Do it after a change to the
math library:

    PREFIX=/path/to/toolchain tools/math-check.py [-n N] [NAME...]

NAME is a function name, for example sin or sinf. With no NAME, the script
examines all functions.
"""
import ctypes
import math
import os
import random
import struct
import subprocess
import sys
import tempfile

LIBM = ctypes.CDLL("libm.so.6")

# name: (arguments, low, high). Each "d" is an argument of the type of the
# function. The inputs are random in [low, high], and half of them have a
# random exponent in the same range of magnitudes.
FUNCS = {
    "sin": ("d", -10, 10), "cos": ("d", -10, 10), "tan": ("d", -1.5, 1.5),
    "asin": ("d", -1, 1), "acos": ("d", -1, 1), "atan": ("d", -100, 100),
    "atan2": ("dd", -10, 10),
    "sinh": ("d", -20, 20), "cosh": ("d", -20, 20), "tanh": ("d", -5, 5),
    "asinh": ("d", -100, 100), "acosh": ("d", 1, 100), "atanh": ("d", -1, 1),
    "exp": ("d", -50, 50), "exp2": ("d", -50, 50), "expm1": ("d", -5, 5),
    "log": ("d", 0, 1000), "log10": ("d", 0, 1000), "log2": ("d", 0, 1000),
    "log1p": ("d", -0.9, 100),
    "pow": ("dd", 0, 10), "sqrt": ("d", 0, 1e6), "cbrt": ("d", -1e6, 1e6),
    "hypot": ("dd", -100, 100),
    "erf": ("d", -4, 4), "erfc": ("d", -4, 10),
    "lgamma": ("d", -10, 30), "tgamma": ("d", 0.1, 20),
    "fmod": ("dd", -100, 100), "remainder": ("dd", -100, 100),
    "floor": ("d", -1e6, 1e6), "ceil": ("d", -1e6, 1e6),
    "trunc": ("d", -1e6, 1e6), "round": ("d", -100, 100),
    "rint": ("d", -100, 100), "logb": ("d", -1e6, 1e6),
    "fma": ("ddd", -100, 100), "fdim": ("dd", -10, 10),
    "nextafter": ("dd", -10, 10), "copysign": ("dd", -10, 10),
}


def bits(t, x):
    """Return the bits of X as an integer of the size of type T."""
    return struct.unpack("<Q" if t == "d" else "<I",
                         struct.pack("<d" if t == "d" else "<f", x))[0]


def ulps(t, a, b):
    """Return the distance in ULP of the results A and B of type T."""
    if math.isnan(a) and math.isnan(b):
        return 0
    if math.isnan(a) or math.isnan(b):
        return float("inf")
    if a == b:
        return 0

    def key(x):
        u = bits(t, x)
        top = 1 << (63 if t == "d" else 31)
        return top - (u - top) if u >= top else u + top
    return abs(key(a) - key(b))


def inputs(t, low, high, n, rnd):
    """Return N random inputs of type T in [LOW, HIGH]."""
    out = []
    for i in range(n):
        if i % 2:
            x = rnd.uniform(low, high)
        else:
            m = max(abs(low), abs(high))
            x = math.copysign(m * 2.0 ** -rnd.uniform(0, 30),
                              -1 if low < 0 and rnd.random() < 0.5 else 1)
            x = min(max(x, low), high)
        if t == "f":
            x = struct.unpack("<f", struct.pack("<f", x))[0]
        out.append(x)
    return out


def program(name, t, args, cols):
    """Return the C source that computes NAME for the inputs COLS."""
    ctype = "double" if t == "d" else "float"
    utype = "unsigned long long" if t == "d" else "unsigned long"
    fmt = "%016llx" if t == "d" else "%08lx"
    n = len(cols[0])
    src = ["#include <math.h>", "#include <stdio.h>", "#include <stdlib.h>",
           "#include <string.h>"]
    for k, col in enumerate(cols):
        vals = ",".join("0x%x" % bits(t, x) for x in col)
        src.append("static const %s in%d[%d] = {%s};" % (utype, k, n, vals))
    call = ", ".join("a%d" % k for k in range(len(args)))
    src += [
        "static %s get(%s u) { %s x; memcpy(&x, &u, sizeof x); return x; }"
        % (ctype, utype, ctype),
        "int main(void) {",
        "  unsigned long cycles = 0;",
        "  for (int i = 0; i < %d; i++) {" % n,
    ]
    # The volatile objects keep the call between the two clock reads.
    for k in range(len(args)):
        src.append("    volatile %s v%d = get(in%d[i]);" % (ctype, k, k))
    src.append("    reset_clock();")
    for k in range(len(args)):
        src.append("    %s a%d = v%d;" % (ctype, k, k))
    src += [
        "    volatile %s r = %s(%s);" % (ctype, name, call),
        "    cycles += clock();",
        "    %s res = r;" % ctype,
        "    %s u; memcpy(&u, &res, sizeof u);" % utype,
        '    printf("%s\\n", u);' % fmt,
        "  }",
        '  printf("cycles %lu\\n", cycles);',
        "  return 0;",
        "}",
    ]
    return "\n".join(src) + "\n"


def check(name, n, prefix, tmp):
    """Build, run and compare NAME. Return a line of the report."""
    base = name[:-1] if name not in FUNCS else name
    t = "f" if name not in FUNCS else "d"
    args, low, high = FUNCS[base]
    rnd = random.Random(name)
    cols = [inputs(t, low, high, n, rnd) for _ in args]
    src = os.path.join(tmp, name + ".c")
    exe = os.path.join(tmp, name)
    with open(src, "w") as f:
        f.write(program(name, t, args, cols))
    bin_ = os.path.join(prefix, "bin")
    subprocess.run([os.path.join(bin_, "mos-sim-clang"), "-Os", src, "-o", exe],
                   check=True)
    out = subprocess.run([os.path.join(bin_, "mos-sim"), exe], check=True,
                         capture_output=True, text=True).stdout.split()
    cycles = int(out[-1])
    fn = getattr(LIBM, name)
    ct = ctypes.c_double if t == "d" else ctypes.c_float
    fn.restype = ct
    fn.argtypes = [ct] * len(args)
    worst, bad, worst_in = 0, 0, None
    for i in range(n):
        a = [c[i] for c in cols]
        want = fn(*a)
        u = int(out[i], 16)
        got = struct.unpack("<d" if t == "d" else "<f",
                            struct.pack("<Q" if t == "d" else "<I", u))[0]
        e = ulps(t, got, want)
        if e > 1:
            bad += 1
        if e > worst:
            worst, worst_in = e, (a, got, want)
    line = "%-11s max %3s ULP  >1 ULP: %3d/%d  %8d cycles/call" % (
        name, worst if worst != float("inf") else "inf", bad, n, cycles // n)
    if worst > 1:
        line += "  worst: %s(%s) = %r, want %r" % (
            name, ", ".join(repr(x) for x in worst_in[0]), worst_in[1],
            worst_in[2])
    return line


def main():
    """Parse the arguments and print the report."""
    argv = sys.argv[1:]
    n = 100
    if argv[:1] == ["-n"]:
        n = int(argv[1])
        argv = argv[2:]
    prefix = os.environ["PREFIX"]
    names = argv or [x for b in FUNCS for x in (b, b + "f")]
    failed = False
    with tempfile.TemporaryDirectory() as tmp:
        for name in names:
            line = check(name, n, prefix, tmp)
            failed |= "worst" in line
            print(line, flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
