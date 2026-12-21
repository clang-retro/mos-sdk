// The parts of the C++26 library that need runtime support from the 6502:
// std::atomic and std::atomic_ref (IRQ-masked operations), std::chrono
// clocks (timespec_get) and std::random_device (getentropy).
// flags: -std=c++2c
// levels: -Os
#include <atomic>
#include <chrono>
#include <cstdint>
#include <print>
#include <random>

namespace {

std::atomic<std::uint8_t> small{1};
std::atomic<int> counter{0};
std::atomic<long> wide{100000};
std::atomic<long long> huge{1};
std::atomic_flag flag = ATOMIC_FLAG_INIT;

/// Exercises the atomic operations of each width.
void atomics() {
  small.fetch_add(2);
  small |= 0x80;
  for (int i = 0; i < 10; ++i)
    counter.fetch_add(i, std::memory_order_relaxed);
  int expected = 45;
  bool swapped = counter.compare_exchange_strong(expected, 50);
  expected = 0;
  bool not_swapped = !counter.compare_exchange_weak(expected, 1);
  wide.fetch_sub(1);
  long old = wide.exchange(7);
  huge.store(huge.load() << 40);
  ++huge;
  bool was_set = flag.test_and_set();
  bool now_set = flag.test();
  flag.clear(std::memory_order_release);
  std::atomic_thread_fence(std::memory_order_seq_cst);

  int plain = 5;
  std::atomic_ref ref(plain);
  ref.fetch_add(10);
  ref.fetch_and(0xd);

  std::println("small {} counter {} swapped {} {} expected {}", +small.load(),
               counter.load(), swapped, not_swapped, expected);
  std::println("wide {} old {} huge {} flag {} {} {}", wide.load(), old,
               huge.load(), was_set, now_set, flag.test());
  std::println("atomic_ref {} lock-free {} {}", plain,
               std::atomic<int>::is_always_lock_free,
               std::atomic<long long>::is_always_lock_free);
}

/// Checks that the clocks run forward and that the simulator gives a date.
void clocks() {
  using namespace std::chrono;
  auto t0 = steady_clock::now();
  volatile long spin = 0;
  for (int i = 0; i < 100; ++i)
    spin = spin + i;
  auto t1 = steady_clock::now();
  std::println("steady_clock forward {} steady {}", t1 > t0,
               steady_clock::is_steady);

  auto days = floor<std::chrono::days>(system_clock::now());
  year_month_day date{days};
  std::println("system_clock after 2025 {}", date.year() > year{2025});
}

/// Checks that std::random_device gives values and that they seed an engine.
void randomness() {
  std::random_device rd;
  unsigned a = rd();
  unsigned b = rd();
  std::minstd_rand engine(rd());
  std::uniform_int_distribution<int> die(1, 6);
  int roll = die(engine);
  std::println("random_device differs {} die in range {}", a != b,
               roll >= 1 && roll <= 6);
}

} // namespace

/// Runs each group of checks.
int main() {
  atomics();
  clocks();
  randomness();
}
