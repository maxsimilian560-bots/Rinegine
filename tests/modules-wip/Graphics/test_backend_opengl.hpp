/**
 * @file
 * @brief Сюит opengl: бэкенд OpenGL под Xvfb (Mesa llvmpipe) — контексты
 * 2.0/3.3/4.6, очистка, отрисовка с readback пикселей, шейдеры, буферы,
 * матричные слоты, legacy клиентские массивы.
 *
 * Требует X-сервер (run_tests.sh поднимает Xvfb). Без дисплея сюит падает
 * с понятной ошибкой, а не молча пропускается.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace GL = Rinegine::Graphics::OpenGL;

/// Растровый фикстур: X11-окно 64×64 с визуалом бэкенда.
struct GLFixture {
  Display* d = nullptr;
  Window w = 0;
  bool ok = false;

  explicit GLFixture(int msaa = 0) {
    // Xvfb иногда кратко отказывает в соединении — ретрай на границе системы.
    for (int attempt = 0; attempt < 5 && !d; ++attempt) {
      d = XOpenDisplay(nullptr);
      if (!d) usleep(100000);
    }
    if (!d) { std::fprintf(stderr, "GLFixture: XOpenDisplay failed (DISPLAY=%s)\n", getenv("DISPLAY") ? getenv("DISPLAY") : "(null)"); return; }
    const int screen = DefaultScreen(d);
    XVisualInfo* vi = GL::ChooseVisual(d, msaa);
    if (!vi) { std::fprintf(stderr, "GLFixture: ChooseVisual failed\n"); XCloseDisplay(d); d = nullptr; return; }
    Colormap cmap = XCreateColormap(d, RootWindow(d, screen), vi->visual, AllocNone);
    XSetWindowAttributes attrs;
    attrs.colormap = cmap;
    attrs.event_mask = ExposureMask;
    w = XCreateWindow(d, RootWindow(d, screen), 0, 0, 64, 64, 0, vi->depth,
      InputOutput, vi->visual, CWColormap | CWEventMask, &attrs);
    XFree(vi);
    XMapWindow(d, w);
    XSync(d, False);
    ok = true;
  }

  G::BackendInitParams params(uint32_t ver = 0) {
    G::BackendInitParams p;
    p.native_display = d;
    p.native_window = reinterpret_cast<void*>(static_cast<uintptr_t>(w));
    p.width = 64;
    p.height = 64;
    p.gl_version = ver;
    p.vsync = false;
    return p;
  }

  ~GLFixture() {
    GL::Shutdown();
    if (w) XDestroyWindow(d, w);
    if (d) XCloseDisplay(d);
  }
};

/// Цвет пикселя (x,y) в GL-координатах (origin слева снизу) совпадает с ожилаемым.
static bool PixelIs(int x, int y, float r, float g, float b, float eps = 0.02f) {
  float px[3] = { 0, 0, 0 };
  glReadPixels(x, y, 1, 1, GL_RGB, GL_FLOAT, px);
  return Tests::Near(px[0], r, eps) && Tests::Near(px[1], g, eps) && Tests::Near(px[2], b, eps);
}

/// Полноэкранный треугольник заданного цвета (ortho уже настроен).
static void DrawFullTriangle(float r, float g, float b) {
  G::Vertex v[3];
  v[0].position = K::vec3<float>(-1, -1, 0);
  v[1].position = K::vec3<float>(3, -1, 0);
  v[2].position = K::vec3<float>(-1, 3, 0);
  for (int i = 0; i < 3; ++i) {
    v[i].color = K::vec4<float>(r, g, b, 1);
    v[i].texcoord = K::vec2<float>(0, 0);
  }
  GL::DrawPolygons(G::DrawMode::Triangles, v, 3);
}

/// Настроить ortho-проекцию [-1,1] и очистить кадр чёрным.
static void SetupOrtho() {
  GL::SetMatrixMode(G::MatrixMode::Projection);
  GL::Ortho(-1, 1, -1, 1, -1, 1);
  GL::SetMatrixMode(G::MatrixMode::Model);
  GL::LoadIdentity();
  GL::SetMatrixMode(G::MatrixMode::View);
  GL::LoadIdentity();
  GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
}

RGT_CASE(opengl, init_auto_shutdown) {
  GLFixture f;
  RGT_REQUIRE(f.ok); // нужен X-сервер: запускай через run_tests.sh
  RGT_REQUIRE(GL::Init(f.params(0)));
  RGT_CHECK(GL::IsInit());
  const G::BackendInfo info = GL::GetInfo();
  RGT_CHECK(info.name == "OpenGL");
  RGT_CHECK(info.api_version == 200 || info.api_version == 330 || info.api_version == 460);
  RGT_CHECK(info.version.size() > 0);
  RGT_CHECK(info.renderer.size() > 0);
  GL::Shutdown();
  RGT_CHECK(!GL::IsInit());
}

RGT_CASE(opengl, init_versions) {
  const uint32_t versions[3] = { 200, 330, 460 };
  for (int i = 0; i < 3; ++i) {
    GLFixture f;
    RGT_REQUIRE(f.ok);
    RGT_REQUIRE(GL::Init(f.params(versions[i])));
    RGT_CHECK(GL::GetInfo().api_version == versions[i]);
    GL::Shutdown();
  }
}

RGT_CASE(opengl, clear_readback) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(0)));
  GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(1, 0, 0, 1));
  RGT_CHECK(PixelIs(32, 32, 1, 0, 0));
  GL::Clear(static_cast<uint32_t>(G::ClearBits::Color), K::vec4<float>(0, 0.5f, 0, 1));
  RGT_CHECK(PixelIs(0, 0, 0, 0.5f, 0));
}

RGT_CASE(opengl, triangle_330) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  DrawFullTriangle(1, 1, 1);
  RGT_CHECK(PixelIs(32, 32, 1, 1, 1));
  RGT_CHECK(PixelIs(1, 1, 1, 1, 1));
}

RGT_CASE(opengl, triangle_200) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(200)));
  SetupOrtho();
  DrawFullTriangle(0, 1, 1);
  RGT_CHECK(PixelIs(32, 32, 0, 1, 1));
}

RGT_CASE(opengl, triangle_460) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(460)));
  SetupOrtho();
  DrawFullTriangle(1, 0, 1);
  RGT_CHECK(PixelIs(32, 32, 1, 0, 1));
}

RGT_CASE(opengl, mesh_indexed) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  G::Mesh mesh;
  // квад на весь экран: 4 вершины, 2 треугольника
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
  GL::DrawMesh(mesh);
  RGT_CHECK(PixelIs(32, 32, 0, 1, 0));
  RGT_CHECK(PixelIs(63, 63, 0, 1, 0));
}

RGT_CASE(opengl, shader_custom_and_recompile) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();

  G::ShaderSource src;
  src.vertex = GL::DefaultShaderSource(330).vertex;
  src.fragment =
    "#version 330 core\n"
    "uniform vec4 u_color;\n"
    "out vec4 Frag;\n"
    "void main() { Frag = u_color; }\n";
  const G::ShaderHandle sh = GL::CreateShader(src);
  RGT_REQUIRE(sh != 0);
  GL::UseShader(sh);
  GL::SetUniformVec4(sh, "u_color", K::vec4<float>(0, 1, 0, 1));
  DrawFullTriangle(1, 1, 1); // цвет вершин игнорируется шейдером
  RGT_CHECK(PixelIs(32, 32, 0, 1, 0));

  // перекомпиляция на лету: тот же хэндл, синий цвет
  src.fragment =
    "#version 330 core\n"
    "uniform vec4 u_color;\n"
    "out vec4 Frag;\n"
    "void main() { Frag = u_color; }\n";
  RGT_REQUIRE(GL::RecompileShader(sh, src));
  GL::SetUniformVec4(sh, "u_color", K::vec4<float>(0, 0, 1, 1));
  GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  DrawFullTriangle(1, 1, 1);
  RGT_CHECK(PixelIs(32, 32, 0, 0, 1));

  GL::DestroyShader(sh);
  GL::UseShader(0); // возврат к встроенной
}

RGT_CASE(opengl, shader_invalid_source) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  G::ShaderSource bad;
  bad.vertex = "#version 330 core\nvoid main() { syntax error here }\n";
  bad.fragment = "#version 330 core\nout vec4 Frag;\nvoid main() { Frag = vec4(1); }\n";
  RGT_CHECK(GL::CreateShader(bad) == 0);
}

RGT_CASE(opengl, buffers_drawarrays) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  G::Vertex v[3];
  v[0].position = K::vec3<float>(-1, -1, 0);
  v[1].position = K::vec3<float>(3, -1, 0);
  v[2].position = K::vec3<float>(-1, 3, 0);
  for (int i = 0; i < 3; ++i) {
    v[i].color = K::vec4<float>(1, 0.5f, 0, 1);
    v[i].texcoord = K::vec2<float>(0, 0);
  }
  const G::BufferHandle buf = GL::CreateBuffer(G::BufferTarget::Vertex);
  RGT_REQUIRE(buf != 0);
  GL::BufferData(buf, v, sizeof(v));
  GL::SetVertexAttributes(buf);
  GL::DrawArrays(G::DrawMode::Triangles, 0, 3);
  RGT_CHECK(PixelIs(32, 32, 1, 0.5f, 0));
  GL::DestroyBuffer(buf);
}

RGT_CASE(opengl, matrix_slots) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  GL::SetMatrixMode(G::MatrixMode::Model);
  GL::LoadIdentity();
  GL::Translatef(1, 2, 3);
  G::mat4 m = GL::GetMatrix(G::MatrixMode::Model);
  RGT_CHECK(Tests::Near(m.at(0, 3), 1) && Tests::Near(m.at(1, 3), 2) && Tests::Near(m.at(2, 3), 3));
  GL::Rotatef(90, 0, 0, 1);
  m = GL::GetMatrix(G::MatrixMode::Model);
  // T * R: колонка 0 = (0,1,0,0)
  RGT_CHECK(Tests::Near(m.at(0, 0), 0) && Tests::Near(m.at(1, 0), 1));
  GL::Scalef(2, 2, 2);
  m = GL::GetMatrix(G::MatrixMode::Model);
  RGT_CHECK(Tests::Near(m.at(1, 0), 2));
  GL::SetMatrixMode(G::MatrixMode::Projection);
  GL::LoadIdentity();
  const G::mat4 custom = G::perspective(G::radians(60.0f), 1.0f, 0.1f, 100.0f);
  GL::LoadMatrixf(custom);
  RGT_CHECK(Tests::NearM(GL::GetMatrix(G::MatrixMode::Projection), custom));
}

RGT_CASE(opengl, legacy_client_arrays_200) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(200)));
  SetupOrtho();
  const float verts[9] = { -1, -1, 0, 3, -1, 0, -1, 3, 0 };
  const float colors[12] = { 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1 };
  GL::VertexPointer(3, GL_FLOAT, 0, verts);
  GL::ColorPointer(4, GL_FLOAT, 0, colors);
  GL::EnableClientState(0);
  GL::EnableClientState(1);
  GL::DrawArrays(G::DrawMode::Triangles, 0, 3);
  RGT_CHECK(PixelIs(32, 32, 1, 1, 0));
  GL::DisableClientState(0);
  GL::DisableClientState(1);
}