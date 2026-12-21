// std::to_chars of floating-point values. Small targets use exact
// big-integer conversions in place of the Ryu tables.
// flags: -std=c++2c
// levels: -Os
#include <charconv>
#include <cstdio>

namespace {

/// Writes value with std::to_chars in format fmt, with precision when it is
/// not negative.
template <class T>
void show(T value, std::chars_format fmt, int precision) {
  static char buffer[320];
  std::to_chars_result r = precision < 0 ? std::to_chars(buffer, buffer + sizeof(buffer), value, fmt)
                                         : std::to_chars(buffer, buffer + sizeof(buffer), value, fmt, precision);
  *r.ptr = '\0';
  std::fputs(buffer, stdout);
  std::fputc(' ', stdout);
}

} // namespace

/// Converts values that test the rounding, the range and each format.
int main() {
  volatile double values[] = {0.1, 2.0 / 3, 9.995, 0.5, 2.5, 1e23, 5e-324, 1.7976931348623157e308, 0.0};
  for (double v : values) {
    show(v, std::chars_format::general, -1);
    show(v, std::chars_format::fixed, 2);
    show(v, std::chars_format::scientific, 3);
    show(v, std::chars_format::general, 4);
    std::fputc('\n', stdout);
  }
  volatile float floats[] = {1.5f, 0.1f, 3.4028235e38f};
  for (float f : floats) {
    show(f, std::chars_format::general, -1);
    show(f, std::chars_format::scientific, 2);
  }
  std::fputc('\n', stdout);
}
