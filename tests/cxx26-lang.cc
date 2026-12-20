// C++26 language features and vocabulary types with libc++: pack indexing,
// placeholder variables, = delete with a reason, structured bindings as a
// condition, static_assert with a computed message, constexpr placement new,
// saturation arithmetic, std::expected, the monadic std::optional and
// std::variant.
// flags: -std=c++2c
// levels: -Os
#include <cstdint>
#include <expected>
#include <memory>
#include <numeric>
#include <optional>
#include <print>
#include <string_view>
#include <variant>

// Returns the last argument (pack indexing).
template <typename... Ts> constexpr auto last(Ts... ts) { return ts...[sizeof...(Ts) - 1]; }

// A deleted function with a reason (= delete("reason")).
void legacy(int) = delete("use modern() instead");
// Returns i + 1.
constexpr int modern(int i) { return i + 1; }

// static_assert with a message that a constant expression computes.
struct Message {
  // The text of the message.
  constexpr const char *data() const { return "int is not 16 or 32 bits"; }
  // The length of the message.
  constexpr std::size_t size() const { return 24; }
};
static_assert(sizeof(int) == 2 || sizeof(int) == 4, Message{});

// Returns 42 from an int that placement new replaced, in a constant
// expression (constexpr placement new).
constexpr int placement() {
  std::allocator<int> a;
  int *p = a.allocate(1);
  std::construct_at(p, 41);
  int old = *p;
  int *q = ::new (p) int(old + 1);
  int v = *q;
  a.deallocate(p, 1);
  return v;
}
static_assert(placement() == 42);

// Returns the value of a decimal digit, or an error.
std::expected<int, std::string_view> parse_digit(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  return std::unexpected("not a digit");
}

struct Pair {
  int a, b;
  // True if the two values differ.
  explicit operator bool() const { return a != b; }
};

// Prints the results of the language features and vocabulary types.
int main() {
  std::println("last {} modern {}", last(1, 'x', 7), modern(1));
  auto _ = std::make_unique<int>(1);
  auto _ = std::make_unique<int>(2); // A second placeholder in the same scope.
  if (auto [a, b] = Pair{3, 4})
    std::println("bound {} {}", a, b);

  std::println("saturate {} {} {}", std::saturating_add<uint8_t>(200, 100),
               std::saturating_sub<int16_t>(-32000, 1000), std::saturating_mul<int8_t>(20, 20));
  std::println("saturate_cast {}", std::saturating_cast<uint8_t>(-5));

  for (char c : std::string_view("7x"))
    if (auto d = parse_digit(c))
      std::println("digit {}", *d);
    else
      std::println("error: {}", d.error());
  auto doubled = parse_digit('4').transform([](int i) { return i * 2; });
  std::println("expected transform {}", doubled.value_or(-1));

  std::optional<int> o = 5;
  std::println("optional {} {}", o.transform([](int i) { return i * 3; }).value_or(0),
               std::optional<int>{}.or_else([] { return std::optional<int>{9}; }).value());

  std::variant<int, std::string_view> var = std::string_view("text");
  std::visit([](auto x) { std::println("variant {}", x); }, var);
  var = 12;
  std::println("variant index {} holds int {}", var.index(), std::holds_alternative<int>(var));

  return 0;
}
