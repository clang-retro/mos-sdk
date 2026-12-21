// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// getentropy (<sys/random.h>) for all platforms. std::random_device uses it.
//
// Most 6502 systems have no source of true random bytes. This version mixes
// the platform clocks (clock and time) and a call counter into a 32-bit
// state, and steps the state with a xorshift generator. The bytes are not
// secret and not suitable for cryptography. A platform with a hardware random
// source (for example POKEY on the Atari 8-bit) defines its own getentropy.

#include <errno.h>
#include <sys/random.h>
#include <time.h>

/// Return X mixed by one step of the xorshift32 generator.
static unsigned long xorshift32(unsigned long x) {
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return x;
}

/// Fill BUFFER with LENGTH bytes from the clocks and a xorshift generator.
/// Return 0, or -1 with errno EINVAL if LENGTH is more than GETENTROPY_MAX.
__attribute__((weak)) int getentropy(void *buffer, size_t length) {
  static unsigned long state = 0x6502c0deUL;
  if (length > GETENTROPY_MAX) {
    errno = EINVAL;
    return -1;
  }
  state ^= (unsigned long)clock();
  state ^= (unsigned long)time(NULL) * 0x9e3779b9UL;
  state = xorshift32(state | 1);
  unsigned char *out = buffer;
  for (size_t i = 0; i < length; ++i) {
    state = xorshift32(state);
    out[i] = (unsigned char)(state >> 24);
  }
  return 0;
}
