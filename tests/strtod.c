// strtod, strtof, strtold and atof.
#include "math-test.h"

// Print the bits of D in hexadecimal.
static void print_bits(double d) {
  uint64_t u;
  memcpy(&u, &d, 8);
  printf("%08lx%08lx", (unsigned long)(u >> 32),
         (unsigned long)(u & 0xffffffff));
}

static const char *const strings[] = {
    "3.14159",
    "1e308",
    "1.7976931348623157e308",
    "1e309",
    "4.9e-324",
    "2.2250738585072011e-308",
    "0x1.8p3",
    "-inf",
    "  +12.5e-1xyz",
    "123456789012345678901234567890",
    "0.1",
    "9007199254740993",
    ".5",
    "5.",
    "e5",
    "0x",
    "1e-400",
    "-0",
    "6.02214076e23",
    "nan(0)",
    "0x1p-1074",
    "0x1.fffffffffffff8p1023",
    "0xA.Bp-2",
    "0x1p99999999",
};

static const char *const fstrings[] = {
    "3.4028235e38", "1e39", "1e-45", "0.1", "16777217", "-2.5e-3",
};

int main(void) {
  // strtod, strtof and atof.
  for (unsigned i = 0; i < sizeof strings / sizeof strings[0]; i++) {
    char *end;
    errno = 0;
    double d = strtod(strings[i], &end);
    printf("strtod %-32s ", strings[i]);
    print_bits(d);
    printf(" +%d%s\n", (int)(end - strings[i]),
           errno == ERANGE ? " ERANGE" : "");
  }
  for (unsigned i = 0; i < sizeof fstrings / sizeof fstrings[0]; i++) {
    char *end;
    errno = 0;
    float f = strtof(fstrings[i], &end);
    uint32_t u;
    memcpy(&u, &f, 4);
    printf("strtof %-16s %08lx +%d%s\n", fstrings[i], (unsigned long)u,
           (int)(end - fstrings[i]), errno == ERANGE ? " ERANGE" : "");
  }
  check(atof("-1.5e2") == -150.0 && strtold("0.25", NULL) == 0.25L,
        "atof and strtold");

  return summary();
}
