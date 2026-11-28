/**
 * @file
 * @brief Альтернативный вход: обычный main() + Rinegine::Kernel::Run().
 *
 * RinegineLib подавляет авто-main фреймворка из interPoint.hpp, чтобы
 * пользовательский main не конфликтовал с ним. EntryPoint при этом
 * вызывается явно через Run().
 *
 * Сборка из корня фреймворка:
 *   echo linux-wkernel.rgset | ./bin/rgcmd
 *   echo run_demo.rgset      | ./bin/rgcmd
 */

#define RinegineLib // отключить авто-main фреймворка: свой main ниже
#define RG_DEBUG
#include <Rinegine/WIP/Kernel.hpp>

static int user_main() {
  Rinegine::Kernel::Debug::no_close();
  rg_cout << "Run() entry: ok\n";
  return 0;
}

int main(int argc, char* argv[]) {
  return Rinegine::Kernel::Run(argc, argv, user_main);
}
