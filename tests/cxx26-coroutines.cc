// Coroutines (C++26, libc++): a generator, a lazy task that awaits other
// tasks with symmetric transfer, and a coroutine frame allocated by the
// promise type.
// flags: -std=c++2c
// levels: -Os
#include <coroutine>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <optional>
#include <print>
#include <utility>

// A generator of values of type T.
template <typename T> class Generator {
public:
  struct promise_type {
    std::optional<T> value;
    // Returns the generator that owns this coroutine.
    Generator get_return_object() { return Generator{Handle::from_promise(*this)}; }
    // Starts suspended: the first resume runs the body.
    std::suspend_always initial_suspend() noexcept { return {}; }
    // Stays suspended at the end, for the owner to destroy.
    std::suspend_always final_suspend() noexcept { return {}; }
    // Keeps v for next() and suspends.
    std::suspend_always yield_value(T v) noexcept {
      value = v;
      return {};
    }
    // The end of the generator.
    void return_void() noexcept {}
    // There are no exceptions: stop.
    void unhandled_exception() noexcept { std::terminate(); }
  };
  using Handle = std::coroutine_handle<promise_type>;

  // Takes the coroutine of o.
  Generator(Generator &&o) noexcept : h_(std::exchange(o.h_, {})) {}
  // Destroys the coroutine.
  ~Generator() {
    if (h_)
      h_.destroy();
  }

  // Returns the next value, or nothing at the end.
  std::optional<T> next() {
    h_.promise().value.reset();
    h_.resume();
    return h_.promise().value;
  }

private:
  // Owns the coroutine h.
  explicit Generator(Handle h) : h_(h) {}
  Handle h_;
};

// Yields the first n Fibonacci numbers.
Generator<uint16_t> fibonacci(int n) {
  uint16_t a = 0, b = 1;
  for (int i = 0; i < n; i++) {
    co_yield a;
    b = std::exchange(a, b) + b;
  }
}

// Yields the characters of s.
Generator<char> letters(const char *s) {
  while (*s)
    co_yield *s++;
}

// A lazy task that gives a value of type T. Awaiting a task starts it; when
// it finishes it resumes the awaiting coroutine (symmetric transfer).
template <typename T> class Task {
public:
  struct promise_type {
    T value{};
    std::coroutine_handle<> continuation = std::noop_coroutine();
    // Returns the task that owns this coroutine.
    Task get_return_object() { return Task{Handle::from_promise(*this)}; }
    // Starts suspended: the first resume runs the body.
    std::suspend_always initial_suspend() noexcept { return {}; }
    struct FinalAwaiter {
      // Always suspends at the end.
      bool await_ready() noexcept { return false; }
      // Resumes the awaiting coroutine (symmetric transfer).
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept {
        return h.promise().continuation;
      }
      // Never runs: the coroutine is not resumed after its end.
      void await_resume() noexcept {}
    };
    // At the end, resumes the awaiting coroutine.
    FinalAwaiter final_suspend() noexcept { return {}; }
    // Keeps the result.
    void return_value(T v) noexcept { value = v; }
    // There are no exceptions: stop.
    void unhandled_exception() noexcept { std::terminate(); }
  };
  using Handle = std::coroutine_handle<promise_type>;

  // Takes the coroutine of o.
  Task(Task &&o) noexcept : h_(std::exchange(o.h_, {})) {}
  // Destroys the coroutine.
  ~Task() {
    if (h_)
      h_.destroy();
  }

  // A task always starts when awaited.
  bool await_ready() noexcept { return false; }
  // Starts the task; it resumes caller at its end.
  std::coroutine_handle<> await_suspend(std::coroutine_handle<> caller) noexcept {
    h_.promise().continuation = caller;
    return h_;
  }
  // Returns the result of the task.
  T await_resume() noexcept { return h_.promise().value; }

  // Runs the task to its end from a function that is not a coroutine.
  T run() {
    h_.resume();
    return h_.promise().value;
  }

private:
  // Owns the coroutine h.
  explicit Task(Handle h) : h_(h) {}
  Handle h_;
};

// Returns x * x.
Task<int32_t> square(int32_t x) { co_return x * x; }

// Returns the sum of the squares of 1 to n, each from a task.
Task<int32_t> sum_of_squares(int n) {
  int32_t sum = 0;
  for (int i = 1; i <= n; i++)
    sum += co_await square(i);
  co_return sum;
}

// A deep chain of tasks: without symmetric transfer, each level would use
// stack.
Task<int32_t> chain(int depth) {
  if (depth == 0)
    co_return 0;
  co_return 1 + co_await chain(depth - 1);
}

// A coroutine whose promise allocates the frame from a fixed arena.
struct Arena {
  alignas(std::max_align_t) static inline unsigned char memory[256];
  static inline std::size_t used;
  static inline int allocations;
};

struct ArenaCounter {
  struct promise_type {
    int value = 0;
    // Allocates the coroutine frame from the arena.
    static void *operator new(std::size_t size) {
      if (Arena::used + size > sizeof(Arena::memory))
        std::abort();
      void *p = Arena::memory + Arena::used;
      Arena::used += size;
      Arena::allocations++;
      return p;
    }
    // The arena frees nothing.
    static void operator delete(void *, std::size_t) {}
    // Returns the object that holds this coroutine.
    ArenaCounter get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
    // Runs the body at once.
    std::suspend_never initial_suspend() noexcept { return {}; }
    // Stays suspended at the end, for the owner to destroy.
    std::suspend_always final_suspend() noexcept { return {}; }
    // Keeps the result.
    void return_value(int v) noexcept { value = v; }
    // There are no exceptions: stop.
    void unhandled_exception() noexcept { std::terminate(); }
  };
  std::coroutine_handle<promise_type> h;
};

// Returns the sum of 0 to n - 1.
ArenaCounter count_to(int n) {
  int total = 0;
  for (int i = 0; i < n; i++)
    total += i;
  co_return total;
}

// Runs the generators and tasks and prints their results.
int main() {
  auto fib = fibonacci(15);
  std::print("fibonacci:");
  while (auto v = fib.next())
    std::print(" {}", *v);
  std::println();

  auto gen = letters("6502");
  std::print("letters:");
  while (auto c = gen.next())
    std::print(" {}", *c);
  std::println();

  std::println("sum of squares 1..20: {}", sum_of_squares(20).run());
  std::println("chain of 200 tasks: {}", chain(200).run());

  auto counter = count_to(10);
  std::println("arena: value {} done {} allocations {}", counter.h.promise().value, counter.h.done(),
               Arena::allocations);
  counter.h.destroy();
  return 0;
}
