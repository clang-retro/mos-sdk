// std::format and std::print (C++26, libc++): integers of every width,
// bases, fill and alignment, strings, characters, escaped (debug) strings, a
// user-defined formatter and the format functions that write to iterators
// and count characters. cxx26-ranges.cc formats ranges.
// flags: -std=c++2c
// levels: -Os
#include <cstdint>
#include <format>
#include <iterator>
#include <print>
#include <string>
#include <string_view>

struct Point {
  int16_t x, y;
};

// A formatter for a user type. It forwards the format spec to the formatter
// of int16_t.
template <> struct std::formatter<Point> : std::formatter<int16_t> {
  // Writes p as (x, y), each coordinate with the parsed format spec.
  auto format(Point p, std::format_context &ctx) const {
    auto out = std::format_to(ctx.out(), "(");
    ctx.advance_to(out);
    out = std::formatter<int16_t>::format(p.x, ctx);
    out = std::format_to(out, ", ");
    ctx.advance_to(out);
    out = std::formatter<int16_t>::format(p.y, ctx);
    return std::format_to(out, ")");
  }
};

// Prints each kind of formatted value on its own line.
int main() {
  std::println("{} {} {} {}", int8_t{-128}, uint8_t{255}, int16_t{-32768}, uint16_t{65535});
  std::println("{} {}", int32_t{-2147483647 - 1}, uint32_t{4294967295u});
  std::println("{} {}", int64_t{-9223372036854775807 - 1}, uint64_t{18446744073709551615u});
  std::println("{:#x} {:#X} {:#o} {:#b} {:d}", 48879, 48879u, 511, 37, 'A');
  std::println("[{:6}] [{:<6}] [{:^6}] [{:>6}] [{:*^7}]", 42, 42, 42, 42, 42);
  std::println("[{:+}] [{: }] [{:+}] [{:06}] [{:#010x}]", 7, 7, -7, -42, 255);
  std::println("[{:8}] [{:>8}] [{:^8.3}] [{:.2}]", "left", "right", "center", "cut");
  std::println("{} {:c} {:?} {:?}", 'z', 65, '\n', std::string_view("tab\tq\"\\"));
  std::println("{} {} {:d}", true, false, true);
  std::println("{1} {0} {1}", "a", "b");
  int width = 5, precision = 2;
  std::println("[{:{}}] [{:.{}}]", 7, width, "abcdef", precision);

  std::println("{} {:4}", Point{3, -4}, Point{10, 20});

  std::string s = std::format("{:>4}|{:<4}|", 1, 2);
  std::println("{} size {}", s, s.size());
  char buf[8];
  auto r = std::format_to_n(buf, sizeof(buf), "{}{}", 123456, 789);
  std::println("{} {}", std::string_view(buf, r.out), r.size);
  std::println("formatted_size {}", std::formatted_size("{:>10}", 1));
  std::string out;
  std::format_to(std::back_inserter(out), "{}-{}", "back", "inserter");
  std::println("{}", out);
  std::string_view fmt = "{}+{}={}";
  int two = 2, three = 3, five = 5;
  std::println("{}", std::vformat(fmt, std::make_format_args(two, three, five)));
  std::print("no newline ");
  std::print(stdout, "{}\n", "to stdout");
  return 0;
}
