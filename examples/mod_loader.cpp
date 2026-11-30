/**
 * @file
 * @brief Системный пример: загрузка модов через Meta-конфиг
 * (Kernel::ModManager). Читает examples/mods/mods.ini, печатает имена
 * загруженных модов и вызывает экспорт rg_mod_add из примера hello_mod.
 *
 * Сначала собрать мод:  ./examples/mods/build.sh
 * Сборка (из корня фреймворка):
 *   echo /abs/linux-wkernel.rgset | ./bin/rgcmd
 *   echo /abs/mod_loader.rgset | ./bin/rgcmd
 * Запуск из корня фреймворка: ./mod_loader [--config=path]
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>

namespace K = Rinegine::Kernel;

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  String config_path = "examples/mods/mods.ini";
  for (size_t i = 1; i < Main::Arguments.size(); ++i) {
    const String& a = Main::Arguments[i];
    if (a.starts_with("--config="))
      config_path = a.substr(9);
  }

  ModManager mgr;
  size_t loaded = mgr.load_config(config_path);
  rg_cout << "mod_loader: config " << config_path.c_str() << ", "
          << to_string(loaded).c_str() << " mod(s) loaded\n";
  if (loaded == 0) {
    rg_cout << "mod_loader: nothing loaded (build the example mod: ./examples/mods/build.sh)\n";
    return 1;
  }

  for (size_t i = 0; i < mgr.count(); ++i) {
    Mod& m = mgr.at(i);
    rg_cout << "  [" << to_string(i).c_str() << "] " << m.name().c_str()
            << " <- " << m.path().c_str() << "\n";
    using AddFn = int (*)(int, int);
    AddFn add = reinterpret_cast<AddFn>(m.symbol("rg_mod_add"));
    if (add)
      rg_cout << "      rg_mod_add(2, 3) = " << to_string(add(2, 3)).c_str() << "\n";
  }

  mgr.unload_all();
  rg_cout << "mod_loader: unloaded, done\n";
  return 0;
}