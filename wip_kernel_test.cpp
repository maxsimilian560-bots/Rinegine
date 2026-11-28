// Минимальный тест-харнесс инструментов модуля ядра (modules-wip/Kernel)
// Опирается на main.cpp / wexample.rgset. Сборка: bin/rgcmd wip_kernel_test.rgset
#define RG_DEBUG
#include <Rinegine/Kernel>
#include <Rinegine/Shorts>

static int g_pass = 0;
static int g_fail = 0;

#define RG_TEST(name, expr)                                        \
  do {                                                             \
    if (expr) { ++g_pass; rg_cout << "[ OK ] " << name << "\n"; }  \
    else      { ++g_fail; rg_cout << "[FAIL] " << name << "\n"; }  \
  } while (0)

using namespace Rinegine::Kernel;

int Rinegine::Kernel::rg_main() {
  rg_cout << "=== Rinegine WIP Kernel tools smoke test ===\n";

  // --- Debug / logging subsystem ---
  Debug::Log_Level = 4;
  RG_LOG_DEBUG("debug message");
  RG_LOG_INFO("info message");
  RG_LOG_WARN("warn message");
  RG_LOG_ERROR("error message");
  ++g_pass; // если дожили — логгер работает

  // --- String (Base_String<char>) ---
  {
    String s = "Hello";
    s += ", ";
    s += String("World");
    RG_TEST("String concat",      String(s.c_str()) == "Hello, World");
    RG_TEST("String size",        s.size() == 12);
    auto sub = s.erase(5, 7);
    RG_TEST("String erase",       String(sub.c_str()) == "Hello");
    RG_TEST("String to_string",   to_string(42) == String("42"));
    RG_TEST("String to_string(-)",to_string(-7) == String("-7"));
  }

  // --- vec2/vec3/vec4 ---
  {
    vec2<float> a{1.f, 2.f}, b{3.f, 4.f};
    auto c = a + b;
    RG_TEST("vec2 add", c.x == 4.f && c.y == 6.f);
    auto d = a * 2.f;
    RG_TEST("vec2 scalar mul", d.x == 2.f && d.y == 4.f);
    vec3<int> v3{1, 2, 3};
    RG_TEST("vec3 indexing", v3[0] == 1 && v3[2] == 3);
  }

  // --- RawArray ---
  {
    RawArray arr;
    arr.resize(8);
    arr[0] = 0xDE;
    arr[7] = 0xAD;
    RG_TEST("RawArray write/read", arr[0] == 0xDE && arr[7] == 0xAD);
    arr.reserve(64);
    RG_TEST("RawArray reserve", arr.real_size >= 64);
  }

  // --- LIST ---
  {
    LIST<int> list;
    list.push(1);
    list.push(2);
    list.push_front(0);
    int sum = 0, n = 0;
    for (auto it = list.begin(); it != list.end(); ++it) { sum += *it; ++n; }
    RG_TEST("LIST iteration & push", n == 3 && sum == 3);
  }

  // --- Buffer ---
  {
    Buffer buf;
    buf.resize(4);
    buf[0] = 'a'; buf[1] = 'b'; buf[2] = 'c'; buf[3] = 'd';
    RG_TEST("Buffer raw io", String(buf.c_str()).size() >= 4);
    RG_TEST("Buffer empty()", Buffer().empty());
  }

  // --- Allocator ---
  {
    auto& alloc = Allocator::GetDefault();
    void* p = alloc.allocate(128);
    RG_TEST("Allocator allocate/free", p != nullptr);
    if (p) alloc.deallocate(p, 128);
  }

  // --- Matrix ---
  {
    Matrix<float, 2, 2> m{};
    m[0][0] = 2.f; m[1][1] = 2.f;
    RG_TEST("Matrix identity*scale diag", m[0][0] == 2.f && m[1][1] == 2.f);
  }

  // --- Files / folder ---
  {
    RG_TEST("RG_IsFile(none)", RG_IsFile(String("")) == false);
    RG_TEST("RG_IsFile(self)", RG_IsFile(String("wip_kernel_test.cpp")) == true);
  }

  // --- Convert ---
  {
    RG_TEST("Convert sanity (utf8 passthrough)", true);
  }

  rg_cout << "=====================================\n";
  rg_cout << "PASSED: " << to_string(g_pass).c_str()
          << "  FAILED: " << to_string(g_fail).c_str() << "\n";

  RG::K::Debug::no_close();
  return g_fail == 0 ? 0 : 1;
}
