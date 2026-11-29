/**
 * @file
 * @brief Сюит vulkan: бэкенд Vulkan под Xvfb (llvmpipe/SwiftShader) —
 * контекст, очистка, отрисовка с readback, шейдеры (GLSL→SPIR-V),
 * матричные слоты, тест глубины.
 *
 * ReadPixels Vulkan: origin сверху-слева (в отличие от GL).
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace VK = Rinegine::Graphics::Vulkan;

/// Фикстур: простое X11-окно 64×64 (Vulkan не требует GL-визуала).
struct VKFixture {
  Display* d = nullptr;
  Window w = 0;
  bool ok = false;

  VKFixture() {
    for (int attempt = 0; attempt < 5 && !d; ++attempt) {
      d = XOpenDisplay(nullptr);
      if (!d) usleep(100000);
    }
    if (!d) { std::fprintf(stderr, "VKFixture: XOpenDisplay failed\n"); return; }
    const int screen = DefaultScreen(d);
    w = XCreateSimpleWindow(d, RootWindow(d, screen), 0, 0, 64, 64, 0, 0, 0);
    XMapWindow(d, w);
    XSync(d, False);
    ok = true;
  }

  G::BackendInitParams params() {
    G::BackendInitParams p;
    p.native_display = d;
    p.native_window = reinterpret_cast<void*>(static_cast<uintptr_t>(w));
    p.width = 64;
    p.height = 64;
    p.vsync = false;
    return p;
  }

  ~VKFixture() {
    VK::Shutdown();
    if (w) XDestroyWindow(d, w);
    if (d) XCloseDisplay(d);
  }
};

/// Цвет пикселя через VK::ReadPixels (RGBA8).
static bool VKPixelIs(int x, int y, float r, float g, float b, float eps = 0.02f) {
  BYTE px[4] = { 0, 0, 0, 0 };
  if (!VK::ReadPixels(x, y, 1, 1, px)) return false;
  return Tests::Near(static_cast<float>(px[0]) / 255.0f, r, eps) &&
    Tests::Near(static_cast<float>(px[1]) / 255.0f, g, eps) &&
    Tests::Near(static_cast<float>(px[2]) / 255.0f, b, eps);
}

/// Полноэкранный треугольник с заданной глубиной z.
static void VKFullTriangle(float r, float g, float b, float z) {
  G::Vertex v[3];
  v[0].position = K::vec3<float>(-1, -1, z);
  v[1].position = K::vec3<float>(3, -1, z);
  v[2].position = K::vec3<float>(-1, 3, z);
  for (int i = 0; i < 3; ++i) {
    v[i].color = K::vec4<float>(r, g, b, 1);
    v[i].texcoord = K::vec2<float>(0, 0);
  }
  VK::DrawPolygons(G::DrawMode::Triangles, v, 3);
}

static void VKSetupOrtho() {
  VK::SetMatrixMode(G::MatrixMode::Projection);
  VK::Ortho(-1, 1, -1, 1, -1, 1);
  VK::SetMatrixMode(G::MatrixMode::Model);
  VK::LoadIdentity();
  VK::SetMatrixMode(G::MatrixMode::View);
  VK::LoadIdentity();
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
}

RGT_CASE(vulkan, init_shutdown) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  RGT_CHECK(VK::IsInit());
  const G::BackendInfo info = VK::GetInfo();
  RGT_CHECK(info.name == "Vulkan");
  RGT_CHECK(info.renderer.size() > 0);
  VK::Shutdown();
  RGT_CHECK(!VK::IsInit());
}

RGT_CASE(vulkan, clear_readback) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(1, 0, 0, 1));
  RGT_CHECK(VKPixelIs(32, 32, 1, 0, 0));
}

RGT_CASE(vulkan, triangle) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  // Полноэкранный треугольник (гипотенуза через (1,1)) — покрывает весь кадр.
  VKFullTriangle(1, 1, 1, 0);
  RGT_CHECK(VKPixelIs(32, 32, 1, 1, 1));
  // Каждый ReadPixels завершает кадр — повторный draw для новой проверки.
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VKFullTriangle(1, 1, 1, 0);
  RGT_CHECK(VKPixelIs(0, 0, 1, 1, 1));
}

RGT_CASE(vulkan, coverage_yflip) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  // Половинный треугольник (-1,-1),(1,-1),(-1,1): после Y-flip бэкенда
  // покрывает верхнюю левую половину кадра (fb x+y <= 64).
  G::Vertex v[3];
  v[0].position = K::vec3<float>(-1, -1, 0);
  v[1].position = K::vec3<float>(1, -1, 0);
  v[2].position = K::vec3<float>(-1, 1, 0);
  for (int i = 0; i < 3; ++i) {
    v[i].color = K::vec4<float>(1, 1, 1, 1);
    v[i].texcoord = K::vec2<float>(0, 0);
  }
  VK::DrawPolygons(G::DrawMode::Triangles, v, 3);
  // Один readback на кадр. Y-flip сохраняет экранную ориентацию:
  // GL-нижний-левый треугольник = экранный нижний-левый = fb (x мал, y велик).
  RGT_CHECK(VKPixelIs(8, 56, 1, 1, 1));
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VK::DrawPolygons(G::DrawMode::Triangles, v, 3);
  RGT_CHECK(VKPixelIs(56, 8, 0, 0, 0));
}

RGT_CASE(vulkan, mesh_indexed) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  G::Mesh mesh;
  const K::vec3<float> pos[4] = {
    K::vec3<float>(-1, -1, 0), K::vec3<float>(1, -1, 0),
    K::vec3<float>(1, 1, 0), K::vec3<float>(-1, 1, 0)
  };
  for (int i = 0; i < 4; ++i) {
    G::Vertex v;
    v.position = pos[i];
    v.color = K::vec4<float>(0, 1, 0, 1);
    v.texcoord = K::vec2<float>(0, 0);
    mesh.vertices.push_back(v);
  }
  const uint32_t idx[6] = { 0, 1, 2, 0, 2, 3 };
  for (int i = 0; i < 6; ++i) mesh.indices.push_back(idx[i]);
  VK::DrawMesh(mesh);
  RGT_CHECK(VKPixelIs(32, 32, 0, 1, 0));
}

RGT_CASE(vulkan, shader_recompile) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  G::ShaderSource src;
  src.vertex = VK::DefaultShaderSource().vertex;
  src.fragment =
    "#version 450\n"
    "layout(location=0) in vec4 color;\n"
    "layout(location=1) in vec2 texCoord;\n"
    "layout(location=0) out vec4 Frag;\n"
    "void main() { Frag = vec4(0.0, 1.0, 0.0, 1.0); }\n";
  const G::ShaderHandle sh = VK::CreateShader(src);
  RGT_REQUIRE(sh != 0);
  VK::UseShader(sh);
  VKFullTriangle(1, 1, 1, 0);
  RGT_CHECK(VKPixelIs(32, 32, 0, 1, 0));
  // перекомпиляция на лету: синий
  src.fragment =
    "#version 450\n"
    "layout(location=0) in vec4 color;\n"
    "layout(location=1) in vec2 texCoord;\n"
    "layout(location=0) out vec4 Frag;\n"
    "void main() { Frag = vec4(0.0, 0.0, 1.0, 1.0); }\n";
  RGT_REQUIRE(VK::RecompileShader(sh, src));
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VKFullTriangle(1, 1, 1, 0);
  RGT_CHECK(VKPixelIs(32, 32, 0, 0, 1));
  VK::DestroyShader(sh);
}

RGT_CASE(vulkan, shader_invalid_source) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  G::ShaderSource bad;
  bad.vertex = "#version 450\nvoid main() { syntax error here }\n";
  bad.fragment = VK::DefaultShaderSource().fragment;
  RGT_CHECK(VK::CreateShader(bad) == 0);
}

RGT_CASE(vulkan, matrix_slots) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VK::SetMatrixMode(G::MatrixMode::Model);
  VK::LoadIdentity();
  VK::Translatef(1, 2, 3);
  G::mat4 m = VK::GetMatrix(G::MatrixMode::Model);
  RGT_CHECK(Tests::Near(m.at(0, 3), 1) && Tests::Near(m.at(1, 3), 2) && Tests::Near(m.at(2, 3), 3));
  VK::SetMatrixMode(G::MatrixMode::Projection);
  const G::mat4 custom = G::ortho(0, 64, 0, 64, -1, 1);
  VK::LoadMatrixf(custom);
  RGT_CHECK(Tests::NearM(VK::GetMatrix(G::MatrixMode::Projection), custom));
}

RGT_CASE(vulkan, depth_test) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VK::SetMatrixMode(G::MatrixMode::Projection);
  VK::Ortho(-1, 1, -1, 1, 0, 1);
  VK::SetMatrixMode(G::MatrixMode::Model);
  VK::LoadIdentity();
  VK::SetMatrixMode(G::MatrixMode::View);
  VK::LoadIdentity();
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  // GL-конвенция: камера смотрит в -Z. Дальний красный (z=-0.8),
  // затем ближний зелёный (z=-0.2) — ближний должен победить.
  VKFullTriangle(1, 0, 0, -0.8f);
  VKFullTriangle(0, 1, 0, -0.2f);
  RGT_CHECK(VKPixelIs(32, 32, 0, 1, 0));
}