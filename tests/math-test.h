// Shared code of the math tests (math-*.c): a table of results from the
// host C library (glibc) and checks. A result passes when it is within a
// few ULP (units in the last place) of the table. The 6502 programs must
// fit in 64 KiB, so each math-*.c file tests some of the functions.
// tools/math-check.py does a longer test.
#ifndef MATH_TEST_H
#define MATH_TEST_H

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const char *name;
  int args;
  double (*f1)(double);
  double (*f2)(double, double);
  double (*f3)(double, double, double);
  double a, b, c, want;
} dcase;

typedef struct {
  const char *name;
  int args;
  float (*f1)(float);
  float (*f2)(float, float);
  float (*f3)(float, float, float);
  float a, b, c, want;
} fcase;

#define C1(f, a, w) {#f, 1, f, 0, 0, a, 0, 0, w}
#define C2(f, a, b, w) {#f, 2, 0, f, 0, a, b, 0, w}
#define C3(f, a, b, c, w) {#f, 3, 0, 0, f, a, b, c, w}
#define F1 C1
#define F2 C2
#define F3 C3

static int failures;

// Return the distance in ULP of the doubles A and B.
static inline uint64_t dulps(double a, double b) {
  if (isnan(a) && isnan(b))
    return 0;
  if (isnan(a) || isnan(b))
    return UINT64_MAX;
  int64_t x, y;
  memcpy(&x, &a, 8);
  memcpy(&y, &b, 8);
  if (x < 0)
    x = INT64_MIN - x;
  if (y < 0)
    y = INT64_MIN - y;
  return x > y ? (uint64_t)x - (uint64_t)y : (uint64_t)y - (uint64_t)x;
}

// Return the distance in ULP of the floats A and B.
static inline uint32_t fulps(float a, float b) {
  if (isnan(a) && isnan(b))
    return 0;
  if (isnan(a) || isnan(b))
    return UINT32_MAX;
  int32_t x, y;
  memcpy(&x, &a, 4);
  memcpy(&y, &b, 4);
  if (x < 0)
    x = INT32_MIN - x;
  if (y < 0)
    y = INT32_MIN - y;
  return x > y ? (uint32_t)x - (uint32_t)y : (uint32_t)y - (uint32_t)x;
}

// Return the allowed error in ULP for the function NAME.
static inline unsigned tolerance(const char *name) {
  return strstr(name, "gamma") ? 64 : 2;
}

// Print the line and count a failure when OK is false.
static inline void check(int ok, const char *what) {
  if (!ok) {
    printf("FAIL %s\n", what);
    ++failures;
  }
}

// Check the table entries and return the number of entries.
static inline unsigned run_tables(const dcase *d, unsigned nd, const fcase *f,
                                  unsigned nf) {
  for (unsigned i = 0; i < nd; i++) {
    const dcase *c = &d[i];
    double r = c->args == 1   ? c->f1(c->a)
               : c->args == 2 ? c->f2(c->a, c->b)
                              : c->f3(c->a, c->b, c->c);
    if (dulps(r, c->want) > tolerance(c->name)) {
      printf("FAIL %s case %u\n", c->name, i);
      ++failures;
    }
  }
  for (unsigned i = 0; i < nf; i++) {
    const fcase *c = &f[i];
    float r = c->args == 1   ? c->f1(c->a)
              : c->args == 2 ? c->f2(c->a, c->b)
                             : c->f3(c->a, c->b, c->c);
    if (fulps(r, c->want) > tolerance(c->name)) {
      printf("FAIL %s case %u\n", c->name, i);
      ++failures;
    }
  }
  return nd + nf;
}

// Print the summary and return the exit status.
static inline int summary(void) {
  printf("%s: %d failures\n", failures ? "FAIL" : "ok", failures);
  return failures != 0;
}

#endif // MATH_TEST_H
