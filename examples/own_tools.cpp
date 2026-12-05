/**
 * @file
 * @brief Собственные версии стандартных инструментов ядра: FormatToN
 * (замена std-format), OutStream/InStream (замена iostream), Action
 * (замена function), WString, initializer_list (свой заголовок),
 * RemoveFolder (замена std-filesystem). Без std.
 *
 * Сборка из корня фреймворка:
 *   bash tests/modules-wip/Kernel/build.sh   # librg-wip-kernel.a
 *   echo own_tools.rgset | ./bin/rgcmd       # ./own_tools
 */

#define RG_DEBUG
#include <Rinegine/WIP/Kernel.hpp>
#include <Rinegine/WIP/Shorts.hpp>
#include <cstdio>

RG_MAIN() {
  using namespace rg::Kernel;
  Debug::no_close();

  // FormatToN: форматирование в буфер без std
  char buf[64];
  size_t n = FormatToN(buf, sizeof(buf), "x={:d} hex={:#x} s={}", 42, 255, "ok");
  buf[n] = 0; // FormatToN пишет без NUL (как format_to_n)
  rg_cout << "format: " << buf << " (" << n << " chars)\n";

  // Buffer<N> поверх собственного формат-движка
  Buffer<64> b("value={}", 2.5);
  rg_cout << "buffer: " << b.c_str() << "\n";

  // OutStream: целые/bool/float/строки + манипулятор endl
  rg_cout << "out: " << 7 << " " << true << " " << 2.5 << " " << String("str") << endl;

  // InStream: разбор токенов (временный файл C-слоя, без std)
  ::FILE* f = ::tmpfile();
  if (f != nullptr) {
    ::fputs("123 4.5 token\n", f);
    ::rewind(f);
    InStream in(static_cast<void*>(f));
    int iv = 0;
    double dv = 0;
    String sv;
    in >> iv >> dv >> sv;
    ::fclose(f);
    rg_cout << "in: " << iv << " " << dv << " " << sv << "\n";
  }

  // Action: type-erased callable на Allocator, move-only
  int sum = 0;
  Action add([&sum] { sum += 10; });
  add();
  Action moved(Util::move(add));
  moved();
  rg_cout << "action: sum=" << sum << "\n";
  rg_cout << "trycatch: rc=" << TryCatch(Action([] {})) << "\n";

  // WString: широкие строки на CharTraits<wchar_t>
  WString w = L"Привет";
  w += L", мир";
  rg_cout << "wstring: size=" << w.size() << " eq=" << (w == L"Привет, мир") << "\n";

  // initializer_list: собственный заголовок, brace-init Array
  Array<int> a{ 1, 2, 3 };
  a = { 4, 5 };
  rg_cout << "initializer_list: size=" << a.size() << " back=" << a.back() << "\n";

  // remove_folder: рекурсивное удаление без std-filesystem
  create_folder(String(".rgk_own"));
  create_folder(String(".rgk_own/sub"));
  Stream note = File::open(".rgk_own/sub/note.txt",
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  note.write("own", 3);
  note.close_stream();
  rg_cout << "remove: " << remove_folder(String(".rgk_own"))
    << " exists=" << is_directory(String(".rgk_own")) << "\n";

  return 0;
}
