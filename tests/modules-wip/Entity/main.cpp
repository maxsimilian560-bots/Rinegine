/**
 * @file
 * @brief Тест-драйвер модуля Rinegine WIP Entity.
 *
 * Сборка: tests/modules-wip/Entity/build.sh. Запуск без аргументов — все
 * тесты; имя сюита/кейса — подмножество; --list — список.
 * Коды возврата: 0 всё прошло, 1 провалы, 2 неверный фильтр.
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/Kernel>
#include <Rinegine/WIP/Entity>

// Shorts подключается ПОСЛЕ модулей: гарды RINEGINE_W* включают алиасы K/E.
#include <Rinegine/Shorts>

// Алиас E из Shorts указывает именно на Entity (compile-time проверка).
static_assert(Rinegine::Kernel::Util::is_same_v<rg::E::World, Rinegine::Entity::World>);

#include "harness.hpp"

namespace K = Rinegine::Kernel;
namespace Entity = Rinegine::Entity;
namespace Graphics = Rinegine::Graphics;
namespace Sound = Rinegine::Sound;
using namespace Rinegine::Entity::Tests;

#include "test_entity.hpp"
#include "test_world.hpp"
#include "test_material.hpp"
#include "test_player.hpp"

// Инициализация аллокатора до main() с приглушённым stdout.
namespace {
  struct QuietAllocatorBoot {
    QuietAllocatorBoot() {
      fflush(stdout);
      int saved = dup(1);
      int nullfd = open("/dev/null", O_WRONLY);
      if (nullfd >= 0) { dup2(nullfd, 1); close(nullfd); }
      K::Allocator::GetDefault().init();
      fflush(stdout);
      if (saved >= 0) { dup2(saved, 1); close(saved); }
    }
  };
  QuietAllocatorBoot quiet_boot;
}

int K::rg_main() {
  using namespace Rinegine::Entity::Tests;

  K::Array<K::String> filters;
  bool want_list = false;
  for (size_t i = 1; i < K::Main::Arguments.size(); ++i) {
    const K::String& arg = K::Main::Arguments[i];
    if (arg == "--list") want_list = true;
    else filters.push_back(arg);
  }

  Entry* all = CaseStorage();
  const size_t all_count = CaseCount();

  if (want_list) {
    for (size_t i = 0; i < all_count; ++i)
      rg_cout << (K::String(all[i].suite) + "." + all[i].name).c_str() << "\n";
    return 0;
  }

  K::Array<bool> selected;
  selected.resize(all_count);
  for (size_t i = 0; i < all_count; ++i) {
    K::String full = K::String(all[i].suite) + "." + all[i].name;
    selected[i] = filters.empty();
    for (size_t f = 0; f < filters.size(); ++f)
      if (filters[f] == all[i].suite || filters[f] == full) selected[i] = true;
  }

  size_t total = 0;
  for (size_t i = 0; i < all_count; ++i) if (selected[i]) ++total;
  rg_cout << "[==========] Rinegine WIP Entity tests: " << K::to_string(total).c_str()
          << " case(s) selected\n";

  size_t passed = 0;
  K::Array<K::String> failed;
  for (size_t i = 0; i < all_count; ++i) {
    if (!selected[i]) continue;
    const Entry& e = all[i];
    CurrentFailures() = 0;
    CurrentFailLog() = K::String();
    rg_cout << "[ RUN      ] " << e.suite << "." << e.name << "\n";
    try {
      e.fn();
    } catch (const Abort&) {
    } catch (...) {
      ++CurrentFailures();
      CurrentFailLog() += K::String("    unexpected exception\n");
    }
    if (CurrentFailures() == 0) {
      ++passed;
      rg_cout << "[       OK ] " << e.suite << "." << e.name << "\n";
    } else {
      failed.push_back(K::String(e.suite) + "." + e.name);
      rg_cout << CurrentFailLog().c_str();
      rg_cout << "[  FAILED  ] " << e.suite << "." << e.name << "\n";
    }
  }

  rg_cout << "[==========] " << K::to_string(total).c_str() << " case(s) ran\n";
  rg_cout << "[  PASSED  ] " << K::to_string(passed).c_str() << "\n";
  if (!failed.empty()) {
    rg_cout << "[  FAILED  ] " << K::to_string(failed.size()).c_str() << " case(s):\n";
    for (size_t i = 0; i < failed.size(); ++i)
      rg_cout << "  " << failed[i].c_str() << "\n";
    return 1;
  }
  return 0;
}