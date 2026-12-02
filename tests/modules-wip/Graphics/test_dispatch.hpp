/**
 * @file
 * @brief Сюит dispatch: таблица указателей BackendApi, Renderer,
 * runtime-переключение OpenGL↔Vulkan на границе кадра, заглушки DirectX,
 * микробенчмарк if-диспетчеризации vs таблицы (dispatch.benchmark).
 *
 * Требует X-сервер (run_tests.sh поднимает Xvfb).
 */

#include <time.h>

namespace {

  /// Фикстур: X11-окно 64×64 с визуалом GL + Renderer на OpenGL.
  struct DispatchFixture {
    G::X11::Window win;
    bool ok = false;
    DispatchFixture() {
      Display* probe = nullptr;
      for (int attempt = 0; attempt < 5 && !probe; ++attempt) {
        probe = XOpenDisplay(nullptr);
        if (!probe) usleep(100000);
      }
      if (!probe) { fprintf(stderr, "DispatchFixture: XOpenDisplay failed\n"); return; }
      XVisualInfo* vi = GL::ChooseVisual(probe, 0);
      XCloseDisplay(probe);
      if (!vi) { fprintf(stderr, "DispatchFixture: ChooseVisual failed\n"); return; }
      G::WindowSettings ws;
      ws.resolution = K::vec2<uint32_t>(64, 64);
      ws.name = "dispatch-test";
      if (!win.init(ws, vi)) { XFree(vi); fprintf(stderr, "DispatchFixture: win.init failed\n"); return; }
      XFree(vi);
      G::BackendInitParams p;
      p.native_display = win.native_display();
      p.native_window = win.native_window();
      p.width = 64;
      p.height = 64;
      p.vsync = false;
      ok = G::GetRenderer().Init(G::Api::OpenGL, p);
      if (!ok) fprintf(stderr, "DispatchFixture: Renderer Init failed\n");
    }
    ~DispatchFixture() {
      G::GetRenderer().Shutdown();
      win.close();
    }
  };

  double now_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<double>(ts.tv_sec) * 1e9 + static_cast<double>(ts.tv_nsec);
  }

} // namespace

RGT_CASE(dispatch, table_and_names) {
  RGT_CHECK(String(G::ApiName(G::Api::OpenGL)) == "OpenGL");
  RGT_CHECK(String(G::ApiName(G::Api::Vulkan)) == "Vulkan");
  RGT_CHECK(String(G::ApiName(G::Api::DirectX)) == "DirectX");
  const G::BackendApi& gl = G::GetBackendApi(G::Api::OpenGL);
  const G::BackendApi& vk = G::GetBackendApi(G::Api::Vulkan);
  const G::BackendApi& dx = G::GetBackendApi(G::Api::DirectX);
  RGT_CHECK(gl.Init == &GL::Init);
  RGT_CHECK(vk.DrawMesh == &G::Vulkan::DrawMesh);
  RGT_CHECK(dx.Init == &G::DirectX::Init);
  // DirectX этап 1: буферы/текстуры/шрифты — безопасные заглушки
  RGT_CHECK(dx.CreateBuffer(G::BufferTarget::Vertex) == 0);
  G::TextureDesc td;
  RGT_CHECK(dx.CreateTexture(td) == 0);
  RGT_CHECK(dx.LoadFont("x.ttf", 16) == 0);
}

RGT_CASE(dispatch, renderer_frame_lifecycle) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  RGT_CHECK(r.IsInit());
  RGT_CHECK(r.CurrentApi() == G::Api::OpenGL);
  RGT_CHECK(!r.FrameOpen());
  RGT_REQUIRE(r.BeginFrame());
  RGT_CHECK(r.FrameOpen());
  RGT_CHECK(!r.BeginFrame()); // повторное открытие запрещено
  r.Clear(static_cast<uint32_t>(G::ClearBits::Color), K::vec4<float>(0, 0, 0, 1));
  r.EndFrame();
  RGT_CHECK(!r.FrameOpen());
  RGT_CHECK(r.GetInfo().name == "OpenGL");
}

RGT_CASE(dispatch, switch_midframe_rejected) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  RGT_REQUIRE(r.BeginFrame());
  RGT_CHECK(!r.SwitchBackend(G::Api::Vulkan)); // кадр открыт — отказ
  RGT_CHECK(r.CurrentApi() == G::Api::OpenGL);
  r.EndFrame();
  RGT_CHECK(r.SwitchBackend(G::Api::OpenGL)); // тот же API — no-op true
}

RGT_CASE(dispatch, switch_gl_vk_readback) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Vertex tri[3];
  tri[0].position = K::vec3<float>(-1, -1, 0);
  tri[1].position = K::vec3<float>(1, -1, 0);
  tri[2].position = K::vec3<float>(0, 1, 0);
  for (int i = 0; i < 3; ++i) {
    tri[i].color = K::vec4<float>(1, 0, 0, 1);
    tri[i].texcoord = K::vec2<float>(0, 0);
  }
  auto draw_and_read = [&](BYTE* px) {
    r.SetMatrixMode(G::MatrixMode::Projection);
    r.LoadIdentity();
    r.SetMatrixMode(G::MatrixMode::View);
    r.LoadIdentity();
    r.SetMatrixMode(G::MatrixMode::Model);
    r.LoadIdentity();
    RGT_REQUIRE(r.BeginFrame());
    r.Clear(static_cast<uint32_t>(G::ClearBits::Color) | static_cast<uint32_t>(G::ClearBits::Depth),
            K::vec4<float>(0, 0, 0, 1));
    r.DrawPolygons(G::DrawMode::Triangles, tri, 3);
    // центр кадра: origin-независимая точка (GL снизу-слева, VK сверху-слева)
    RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, px));
    r.EndFrame();
  };
  BYTE gl_px[4] = { 0, 0, 0, 0 };
  draw_and_read(gl_px);
  RGT_CHECK(gl_px[0] > 200 && gl_px[1] < 50);

  RGT_REQUIRE(r.SwitchBackend(G::Api::Vulkan));
  RGT_CHECK(r.CurrentApi() == G::Api::Vulkan);
  RGT_CHECK(r.GetInfo().name == "Vulkan");
  BYTE vk_px[4] = { 0, 0, 0, 0 };
  draw_and_read(vk_px);
  RGT_CHECK(vk_px[0] > 200 && vk_px[1] < 50);

  RGT_REQUIRE(r.SwitchBackend(G::Api::OpenGL));
  BYTE gl2_px[4] = { 0, 0, 0, 0 };
  draw_and_read(gl2_px);
  RGT_CHECK(gl2_px[0] > 200 && gl2_px[1] < 50);
}

RGT_CASE(dispatch, benchmark_if_vs_pointers) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  const G::BackendApi& t = G::GetBackendApi(G::Api::OpenGL);
  const G::Api api = G::Api::OpenGL;
  const long N = 200000;
  double best_table = 1e18, best_if = 1e18;
  for (int rep = 0; rep < 3; ++rep) {
    double t0 = now_ns();
    for (long i = 0; i < N; ++i) {
      t.SetMatrixMode(G::MatrixMode::Model);
      t.LoadIdentity();
      t.Translatef(1, 2, 3);
      t.Rotatef(1, 0, 1, 0);
    }
    double t1 = now_ns();
    for (long i = 0; i < N; ++i) {
      G::DispatchIf::SetMatrixMode(api, G::MatrixMode::Model);
      G::DispatchIf::LoadIdentity(api);
      G::DispatchIf::Translatef(api, 1, 2, 3);
      G::DispatchIf::Rotatef(api, 1, 0, 1, 0);
    }
    double t2 = now_ns();
    double per_table = (t1 - t0) / static_cast<double>(N * 4);
    double per_if = (t2 - t1) / static_cast<double>(N * 4);
    if (per_table < best_table) best_table = per_table;
    if (per_if < best_if) best_if = per_if;
  }
  rg_cout << "    benchmark: table=" << to_string(best_table).c_str()
          << " ns/call, if=" << to_string(best_if).c_str()
          << " ns/call (min of 3, " << to_string(N * 4).c_str() << " calls each)\n";
  RGT_CHECK(best_table > 0 && best_if > 0);
  // оба механизма работают; победитель обосновывается в документации
  RGT_CHECK(best_table < 10000 && best_if < 10000);
}

RGT_CASE(dispatch, renderer_public_api) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  // Публичный Renderer-интерфейс (med/renderer.hpp) поверх бэкенда.
  G::Renderer& r = G::GetRenderer();
  r.SetViewport(0, 0, 64, 64);
  r.SetMatrixMode(G::MatrixMode::Projection);
  r.Perspective(60.0f, 1.0f, 0.1f, 100.0f);
  r.Frustum(-1, 1, -1, 1, 0.1f, 100.0f);
  r.LoadMatrixf(G::mat4(1.0f));
  r.SetVSync(false);
  RGT_CHECK(r.Params().width == 64);
  RGT_CHECK(r.Params().height == 64);
  G::ShaderSource src;
  src.vertex = GL::DefaultShaderSource(330).vertex;
  src.fragment =
    "#version 330 core\nuniform vec4 u_color;\nout vec4 Frag;\n"
    "void main() { Frag = u_color; }\n";
  const G::ShaderHandle sh = r.CreateShader(src);
  RGT_REQUIRE(sh != 0);
  r.UseShader(sh);
  r.SetUniformFloat(sh, "u_float", 1.0f);
  r.SetUniformInt(sh, "u_int", 1);
  r.SetUniformMat4(sh, "u_mat", G::mat4(1.0f));
  r.SetUniformVec4(sh, "u_color", K::vec4<float>(1, 1, 1, 1));
  RGT_CHECK(r.Params().width == 64);
  r.DestroyShader(sh);
}