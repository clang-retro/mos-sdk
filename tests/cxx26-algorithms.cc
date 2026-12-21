// Range algorithms (C++26, libc++): sort, unique, min and max, searches,
// counts and lazy splitting of a string.
// flags: -std=c++2c
// levels: -Os
#include <algorithm>
#include <array>
#include <print>
#include <ranges>
#include <string_view>
#include <vector>

namespace rv = std::views;

// Prints the results of the range algorithms.
int main() {
  std::vector<int> w{5, 3, 9, 1, 7, 3};
  std::ranges::sort(w);
  auto [first, last] = std::ranges::unique(w);
  w.erase(first, last);
  std::println("sorted unique {}", w);
  std::println("min {} max {}", std::ranges::min(w), std::ranges::max(w));
  std::println("binary search 7: {}", std::ranges::binary_search(w, 7));
  std::println("contains 4: {}", std::ranges::contains(w, 4));
  std::println("starts with 1 3: {}", std::ranges::starts_with(w, std::array{1, 3}));
  auto it = std::ranges::find_if(w, [](int i) { return i > 4; });
  std::println("first above 4: {}", *it);
  std::println("count odd: {}", std::ranges::count_if(w, [](int i) { return i % 2; }));
  std::println("split:");
  for (auto word : std::string_view("one two three") | rv::split(' '))
    std::println("  {}", std::string_view(word));
  return 0;
}
