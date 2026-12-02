/**
 * @file
 * @brief Пример контейнеров и умных указателей ядра (без std): Map<K,V>,
 * UniquePtr/SharedPtr (MakeUnique/MakeShared, UseCount), List, Array +
 * Algo (sort/find/fnv1a). Модель «инвентарь»: предметы во владении
 * UniquePtr, разделяемые ресурсы через SharedPtr, индекс в Map.
 * Идеологически отдельный пример: контейнеры/владение/алгоритмы.
 *
 * Сборка (из корня фреймворка):
 *   bash tests/modules-wip/Kernel/build.sh
 *   echo containers_demo.rgset | ./bin/rgcmd
 * Запуск: ./containers_demo
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>
#include <Rinegine/WIP/Shorts>

namespace K = Rinegine::Kernel;

struct Item {
  K::String name;
  int weight;
  Item(K::String n, int w) : name(K::Util::move(n)), weight(w) {}
};

int K::rg_main() {
  using namespace K;
  Debug::no_close();

  // 1) Map<String, UniquePtr<Item>> — индекс предметов с единоличным владением.
  Map<String, UniquePtr<Item>> inventory;
  inventory.Insert("sword", MakeUnique<Item>(String("sword"), 3));
  inventory.Insert("shield", MakeUnique<Item>(String("shield"), 5));
  inventory.Insert("potion", MakeUnique<Item>(String("potion"), 1));
  rg_cout << "inventory size: " << inventory.Size() << "\n";
  const bool map_ok = inventory.Size() == 3 && inventory.Contains("sword")
    && inventory.Find("shield")->Get()->weight == 5;

  // 2) SharedPtr — разделяемый ресурс со счётчиком ссылок.
  SharedPtr<Item> shared = MakeShared<Item>(String("artifact"), 9);
  rg_cout << "shared use_count: " << shared.UseCount() << "\n";
  {
    SharedPtr<Item> alias = shared; // +1 ссылка
    rg_cout << "shared use_count (alias): " << shared.UseCount() << "\n";
    const bool alias_ok = shared.UseCount() == 2 && alias->weight == 9;
    if (!alias_ok) return 1;
  }
  const bool shared_ok = shared.UseCount() == 1; // alias ушёл
  rg_cout << "shared use_count (after scope): " << shared.UseCount() << "\n";

  // 3) UniquePtr move-семантика (владение передаётся).
  UniquePtr<Item> u = MakeUnique<Item>(String("bow"), 2);
  UniquePtr<Item> u2 = Util::move(u);
  const bool move_ok = !u.IsValid() && u2.IsValid() && u2->name == "bow";
  rg_cout << "unique move: source empty=" << !u.IsValid()
          << " dest=" << u2->name.c_str() << "\n";

  // 4) List — двусвязный список, обход итераторами.
  List<int> order;
  order.push(30);
  order.push(10);
  order.push_front(20);
  int list_sum = 0;
  for (int v : order) list_sum += v;
  rg_cout << "list count: " << order.count << " sum: " << list_sum << "\n";
  const bool list_ok = order.count == 3 && list_sum == 60;

  // 5) Array + Algo::sort / find / fnv1a.
  Array<int> nums{ 5, 3, 8, 1, 9, 2 };
  nums.sort();
  const bool sort_ok = nums[0] == 1 && nums[5] == 9;
  int* hit = Algo::find(nums.begin(), nums.end(), 8);
  const bool find_ok = hit != nums.end() && *hit == 8;
  const size_t h = Algo::fnv1a_bytes("hello", 5);
  rg_cout << "sorted front/back: " << nums[0] << "/" << nums[5]
          << " find(8): " << (find_ok ? "yes" : "no")
          << " fnv1a(hello): " << h << "\n";

  const bool ok = map_ok && shared_ok && move_ok && list_ok && sort_ok && find_ok && h != 0;
  rg_cout << (ok ? "containers_demo: ALL OK\n" : "containers_demo: FAILURE\n");
  return ok ? 0 : 1;
}
