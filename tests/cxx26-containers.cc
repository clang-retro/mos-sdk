// Containers and views of C++26 with libc++: std::unordered_map,
// std::flat_map, std::mdspan, std::span, std::function_ref, std::bitset,
// std::map and the numeric algorithms.
// flags: -std=c++2c
// levels: -Os
#include <array>
#include <bitset>
#include <flat_map>
#include <functional>
#include <map>
#include <mdspan>
#include <numeric>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// Returns f(x), through a std::function_ref.
int apply(std::function_ref<int(int)> f, int x) { return f(x); }

// Prints the contents of each container.
int main() {
  std::unordered_map<std::string, int> counts;
  for (std::string_view w : {"a", "b", "a", "c", "a"})
    ++counts[std::string(w)];
  std::println("counts a={} b={} c={}", counts["a"], counts["b"], counts["c"]);

  std::flat_map<int, char> fm;
  fm[3] = 'c';
  fm[1] = 'a';
  fm[2] = 'b';
  for (auto [k, v] : fm)
    std::print("{}{} ", k, v);
  std::println();

  std::array<int, 6> cells{1, 2, 3, 4, 5, 6};
  std::mdspan grid(cells.data(), 2, 3);
  std::println("mdspan {}x{} [1,2]={}", grid.extent(0), grid.extent(1), grid[1, 2]);
  std::span<int> s(cells);
  std::println("span {} first {} last {}", s.size(), s.front(), s.subspan(4).back());

  std::println("function_ref {}", apply([](int x) { return x * x; }, 12));

  std::bitset<12> bits(0b1010'0110'0001);
  std::println("bitset {} count {} {}", bits.to_string(), bits.count(), bits.test(0));

  std::vector<int> v(5);
  std::iota(v.begin(), v.end(), 1);
  std::println("accumulate {} gcd {} lcm {}", std::accumulate(v.begin(), v.end(), 0), std::gcd(84, 36),
               std::lcm(4, 6));
  std::map<int, std::string_view> m{{2, "two"}, {1, "one"}};
  std::println("map first {} contains 3: {}", m.begin()->second, m.contains(3));
  return 0;
}
