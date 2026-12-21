// Ranges (C++26, libc++): views, ranges::to, fold and the formatting of
// ranges with std::print. cxx26-algorithms.cc tests the range algorithms.
// flags: -std=c++2c
// levels: -Os
#include <algorithm>
#include <array>
#include <cstdint>
#include <print>
#include <ranges>
#include <string_view>
#include <vector>

namespace rv = std::views;

// Prints the results of the views.
int main() {
  auto odd_squares = rv::iota(1, 12) | rv::filter([](int i) { return i % 2; }) |
                     rv::transform([](int i) { return i * i; });
  std::vector<int> v = odd_squares | std::ranges::to<std::vector>();
  std::println("odd squares {}", v);

  std::ranges::reverse(v);
  std::println("reversed {:n}", v);
  std::println("fold {}", std::ranges::fold_left(v, 0, std::plus{}));
  std::println("take 3 {}", v | rv::take(3) | std::ranges::to<std::vector>());
  std::println("stride {}", rv::iota(0, 10) | rv::stride(3) | std::ranges::to<std::vector>());
  std::println("concat {}", rv::concat(std::array{1, 2}, std::vector{3, 4}) | std::ranges::to<std::vector>());
  std::println("indices {}", rv::indices(4) | std::ranges::to<std::vector>());

  std::array<std::string_view, 3> names{"apple", "kiwi", "plum"};
  for (auto [i, n] : rv::enumerate(names))
    std::println("{} {}", i, n);
  for (auto [n, size] : rv::zip(names, names | rv::transform(&std::string_view::size)))
    std::println("{} has {} letters", n, size);
  for (auto [a, b] : names | rv::adjacent<2>)
    std::println("{} < {}: {}", a, b, a < b);

  return 0;
}
