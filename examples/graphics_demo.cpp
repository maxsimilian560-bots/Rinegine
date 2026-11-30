/**
 * @file
 * @brief Демо нового Graphics API: окно X11 + OpenGL-бэкенд, вращающийся
 * треугольник, текст FreeType, обработка событий (resize/close).
 *
 * Сборка (из корня фреймворка):
 *   echo linux-wkernel.rgset | ./bin/rgcmd
 *   echo linux-wgraphics.rgset | ./bin/rgcmd
 *   echo graphics_demo.rgset | ./bin/rgcmd
 * Запуск: ./graphics_demo [--frames=N] (N кадров и выход; без флага — до закрытия окна).
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
// Graphics сам подключает WIP-ядро (цепочка include.hpp).
#include <Rinegine/WIP/Graphics>

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace GL = Rinegine::Graphics::OpenGL;

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  // Лимит кадров для headless-проверок: --frames=N
  long frame_limit = -1;
  for (size_t i = 1; i < Main::Arguments.size(); ++i) {
    const String& a = Main::Arguments[i];
    if (a.starts_with("--frames=")) {
      long n = 0;
      for (size_t c = 9; c < a.size(); ++c) {
        if (a[c] < '0' || a[c] > '9') break;
        n = n * 10 + (a[c] - '0');
      }
      frame_limit = n;
    }
  }

  // Окно X11 с визуалом OpenGL-бэкенда.
  Display* probe = XOpenDisplay(nullptr);
  if (!probe) {
    rg_cout << "graphics_demo: no X display (run under Xvfb or a desktop)\n";
    return 1;
  }
  XVisualInfo* vi = GL::ChooseVisual(probe, 0);
  XCloseDisplay(probe);
  if (!vi) return 1;

  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(800, 600);
  ws.name = "Rinegine Graphics demo";
  if (!win.init(ws, vi)) { XFree(vi); return 1; }
  XFree(vi);

  G::BackendInitParams p;
  p.native_display = win.native_display();
  p.native_window = win.native_window();
  p.width = 800;
  p.height = 600;
  p.vsync = true;
  if (!GL::Init(p)) return 1;

  GL::SetMatrixMode(G::MatrixMode::Projection);
  GL::Ortho(-1, 1, -1, 1, -1, 1);
  GL::SetMatrixMode(G::MatrixMode::View);
  GL::LoadIdentity();

  const G::FontHandle font = GL::LoadFont("/usr/share/fonts/TTF/DejaVuSans.ttf", 24);

  G::Vertex tri[3];
  tri[0].position = K::vec3<float>(0.0f, 0.5f, 0);
  tri[1].position = K::vec3<float>(-0.5f, -0.4f, 0);
  tri[2].position = K::vec3<float>(0.5f, -0.4f, 0);
  tri[0].color = K::vec4<float>(1, 0.3f, 0.3f, 1);
  tri[1].color = K::vec4<float>(0.3f, 1, 0.3f, 1);
  tri[2].color = K::vec4<float>(0.3f, 0.3f, 1, 1);
  for (int i = 0; i < 3; ++i) tri[i].texcoord = K::vec2<float>(0, 0);

  float angle = 0;
  long frames = 0;
  while (!win.should_close()) {
    win.poll_events();
    for (size_t i = 0; i < win.events().size(); ++i) {
      const G::Event& e = win.events()[i];
      if (e.type == G::EventType::Resize) {
        GL::SetViewport(0, 0, e.width, e.height);
        const float aspect = static_cast<float>(e.width) / static_cast<float>(e.height);
        GL::SetMatrixMode(G::MatrixMode::Projection);
        GL::Ortho(-aspect, aspect, -1, 1, -1, 1);
      }
    }
    win.events().clear();

    GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0.08f, 0.08f, 0.12f, 1));
    GL::SetMatrixMode(G::MatrixMode::Model);
    GL::LoadIdentity();
    GL::Rotatef(angle, 0, 0, 1);
    GL::DrawPolygons(G::DrawMode::Triangles, tri, 3);
    if (font)
      GL::DrawText(K::String("Rinegine"), -0.95f, 0.85f, 0.004f, K::vec4<float>(1, 1, 1, 1));
    GL::Present();

    angle += 0.5f;
    ++frames;
    if (frame_limit >= 0 && frames >= frame_limit) break;
  }

  if (font) GL::DestroyFont(font);
  GL::Shutdown();
  rg_cout << "graphics_demo: " << frames << " frame(s) rendered\n";
  return 0;
}