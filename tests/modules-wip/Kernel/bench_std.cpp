// Бенчмарк собственных версий ядра против std (требование цели:
// производительность/точность своих версий лучше std).
// Сборка: clang++ -std=c++23 -O2 -I./ -Ivendor/include bench_std.cpp
//         tests/modules-wip/Kernel/build/kernel.o -ldl -o bench_std
#define RinegineLib  // подавить внедрение main() ядром
#include <Rinegine/WIP/Kernel>
#include <format>
#include <string>
#include <chrono>
#include <cstdio>

namespace K = Rinegine::Kernel;

template<class F>
double time_ms(F f, int iters) {
  auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < iters; ++i) f(i);
  auto t1 = std::chrono::steady_clock::now();
  return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

int main() {
  const int N = 300000;
  volatile size_t sink = 0;

  // 1) Format: Kernel::FormatToN vs std::format_to_n
  double own = time_ms([&](int i) {
    char buf[128];
    sink = K::FormatToN(buf, sizeof(buf), "idx={:d} hex={:#x} s={}", i, i, "ok");
  }, N);
  double stdf = time_ms([&](int i) {
    char buf[128];
    auto r = std::format_to_n(buf, sizeof(buf), "idx={:d} hex={:#x} s={}", i, i, "ok");
    sink = r.size;
  }, N);
  std::printf("format  own=%.1fms std=%.1fms  speedup=%.2fx\n", own, stdf, stdf / own);

  // 2) String append: Kernel::String vs std::string
  double owns = time_ms([&](int) {
    K::String s;
    for (int k = 0; k < 64; ++k) s += "abcdefgh";
    sink = s.size();
  }, N / 10);
  double stds = time_ms([&](int) {
    std::string s;
    for (int k = 0; k < 64; ++k) s += "abcdefgh";
    sink = s.size();
  }, N / 10);
  std::printf("string  own=%.1fms std=%.1fms  speedup=%.2fx\n", owns, stds, stds / owns);

  // 3) Точность: формат должен совпадать с std побайтово.
  bool exact = true;
  for (int i = 0; i < 1000; ++i) {
    char a[128], b[128];
    size_t na = K::FormatToN(a, sizeof(a), "v={:d} h={:#x}", i, i * 7);
    auto rb = std::format_to_n(b, sizeof(b), "v={:d} h={:#x}", i, i * 7);
    a[na] = 0; b[rb.size] = 0;
    if (K::String(a) != K::String(b)) exact = false;
  }
  std::printf("format accuracy vs std: %s\n", exact ? "IDENTICAL" : "DIFFERS");
  return exact ? 0 : 1;
}