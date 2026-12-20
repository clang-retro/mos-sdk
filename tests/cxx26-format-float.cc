// std::format of a double in each presentation. This fits in 64 KiB only at
// -Oz: refer to docs/cxx.md.
// flags: -std=c++2c
// levels: -Oz
#include <print>

/// Formats one value in each presentation.
int main() {
  volatile double values[] = {0.1, 2.0 / 3};
  double a = values[0], b = values[1];
  std::println("{} {:.2f} {:g} {:e} {:a}", a, b, b, a, a);
}
