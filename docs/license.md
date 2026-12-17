# License

Copyright (C) clang-retro contributors and the llvm-mos authors.

The clang-retro MOS SDK is free software under the Apache License v2.0 with LLVM
Exceptions (`Apache-2.0 WITH LLVM-exception`), the license of the LLVM
Project. The full text is in [LICENSE](../LICENSE). If you compile a
program with it and parts of it go into the program, the LLVM exception
lets you distribute the program without the notices that sections 4(a),
4(b) and 4(d) of the license ask for.

The parts imported from the llvm-mos SDK (`CMakeLists.txt`, `cmake/`,
`examples/`, `mos-platform/`, `test/`, `utils/`, `README.llvm-mos-sdk.md`)
are by the llvm-mos authors listed in [AUTHORS](../AUTHORS). They have the
same license, in [LICENSE.llvm-mos-sdk](../LICENSE.llvm-mos-sdk).

The fdlibm files in `mos-platform/common/c/math` (`k_*.c`, `kf_*.c`,
`s_*.c`, `sf_*.c`, `sr_lgamma.c` and `srf_lgamma.c`) come from picolibc.
They have the license of Sun Microsystems, which is in each file: you can
use, copy, change and distribute them if you keep the notice in the
source. A compiled program does not need the notice.

These parts come from other projects and keep their own licenses. The
license file is next to each of them:

- `mos-platform/nes/neslib` (neslib)
- `mos-platform/nes/nesdoug` (nesdoug)
- `mos-platform/nes/famitone2` (FamiTone2)

Each contributor keeps the copyright in their own work and contributes
it under the same license.
