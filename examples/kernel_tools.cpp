/**
 * @file
 * @brief Быстрый старт: по одному примеру на каждый основной инструмент
 * WIP-ядра, с новым фронтенд-синтаксисом (.hpp-вход, RG_MAIN, алиасы rg/K,
 * snake_case-методы, новые операции String/Array).
 *
 * Сборка из корня фреймворка:
 *   echo linux-wkernel.rgset | ./bin/rgcmd   # librg-wip-kernel.a
 *   echo kernel_tools.rgset  | ./bin/rgcmd   # ./kernel_tools
 */

#define RG_DEBUG
#include <Rinegine/WIP/Kernel.hpp> // .hpp-алиас: #define RG_WIP не нужен
#include <Rinegine/WIP/Shorts.hpp> // алиасы rg / RG / K

// LogPost: у каждого класса свой статический пост
namespace {
  struct Device {
    RG_LOGPOST_CREATE_STATIC();
    static void probe() { RG_LOGPOST_INFO_SILENT("probe-ok"); }
  };
}

RG_MAIN() {
  using namespace rg::Kernel;
  Debug::no_close();

  // String: поиск, подстроки, симметричные операторы
  String s = "Hello, World";
  rg_cout << s.substr(7) << " starts_with(Hello)=" << s.starts_with("Hello") << "\n";
  rg_cout << "sym_eq=" << ("Hello, World" == s) << " find(World)=" << s.find("World") << "\n";

  // to_string: целые и дробные
  rg_cout << to_string(42) << " " << to_string(2.5) << "\n";

  // Array: reserve-конструктор, insert/erase, сравнение
  Array<int> a(array_reserve, 8);
  a.push_back(2);
  a.insert(0, 1);
  a.push_back(3);
  rg_cout << "array_eq=" << (a == Array<int>{ 1, 2, 3 }) << " size=" << a.size() << "\n";

  // List (канонический алиас LIST)
  List<int> list;
  list.push(10);
  list.push_front(5);
  rg_cout << *list.front() << " " << *list.back() << "\n";

  // vec и Matrix3D (канонический алиас RG_3DMatrix)
  vec3<float> v{ 1, 2, 3 };
  Matrix3D<int> m(2, 2, 2);
  m.get(1, 1, 1) = 7;
  rg_cout << v.x + v.y + v.z << " " << m.get(1, 1, 1) << "\n";

  // Buffer: format-конструктор
  Buffer<64> buf("x={}", 42);
  rg_cout << buf.c_str() << "\n";

  // SysTime: snake_case-алиасы
  SysTime::update();
  rg_cout << SysTime::year() << "-" << SysTime::month() << "-" << SysTime::day() << "\n";

  // Console: snake_case-алиасы
  Console::write_line(String("console: ok"));

  // Allocator: snake_case-алиас синглтона
  BYTE* p = Allocator::get_default().allocate(16);
  p[0] = 1;
  Allocator::get_default().deallocate(p, 16);

  // File + file_load: запись и чтение файла (канонические snake_case-имена)
  create_folder(String(".rgk_example"));
  Stream f = File::open(".rgk_example/note.txt",
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  f.write("framework", 9);
  f.close_stream();
  rg_cout << file_load(String(".rgk_example/note.txt")) << "\n";
  remove_folder(String(".rgk_example"));

  // LogPost: статический пост класса + локальный пост
  Device::probe();
  rg_cout << Device::RG_HIDDEN_LOGPOST.c_str();
  RG_LOGPOST_CREATE();
  RG_LOGPOST_INFO2("local-post", "demo");

  return 0;
}
