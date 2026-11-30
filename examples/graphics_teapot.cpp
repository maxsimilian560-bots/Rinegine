/**
 * @file
 * @brief Пример высокого уровня Graphics: вращающийся чайник через
 * MeshObject + Scene + Camera + Renderer (без сырой отрисовки).
 * Геометрия — процедурная (teapot_geometry.hpp).
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wgraphics.rgset" | ./bin/rgcmd
 *   echo "$PWD/graphics_teapot.rgset" | ./bin/rgcmd
 * Запуск: ./graphics_teapot [--frames=N] [--check] (под Xvfb для headless).
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include "teapot_geometry.hpp"

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  long frame_limit = -1;
  bool pixel_check = false;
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
    else if (a == "--check") {
      pixel_check = true;
    }
  }

  Display* probe = XOpenDisplay(nullptr);
  if (!probe) {
    rg_cout << "graphics_teapot: no X display (run under Xvfb or a desktop)\n";
    return 1;
  }
  XVisualInfo* vi = G::OpenGL::ChooseVisual(probe, 0);
  XCloseDisplay(probe);
  if (!vi) return 1;

  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(800, 600);
  ws.name = "Rinegine teapot (objects)";
  if (!win.init(ws, vi)) { XFree(vi); return 1; }
  XFree(vi);

  G::BackendInitParams p;
  p.native_display = win.native_display();
  p.native_window = win.native_window();
  p.width = 800;
  p.height = 600;
  p.vsync = true;
  G::Renderer& renderer = G::GetRenderer();
  if (!renderer.Init(G::Api::OpenGL, p)) return 1;

  // Сцена: фон + чайник как MeshObject; камера — перспектива.
  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Perspective;
  scene.camera.position = K::vec3<float>(0, 0.75f, 4.5f);
  scene.camera.fovy = 45.0f;
  scene.camera.aspect = 800.0f / 600.0f;
  scene.Add(new G::Background(K::vec4<float>(0.07f, 0.09f, 0.14f, 1)));
  G::MeshObject* teapot = new G::MeshObject(build_teapot());
  teapot->name = "teapot";
  scene.Add(teapot);

  rg_cout << "graphics_teapot: mesh " << to_string(teapot->GetGeometry().vertices.size()).c_str()
          << " vertices, " << to_string(teapot->GetGeometry().indices.size() / 3).c_str()
          << " triangles (MeshObject + Scene)\n";

  float angle = 0;
  long frames = 0;
  while (!win.should_close()) {
    win.poll_events();
    for (size_t i = 0; i < win.events().size(); ++i) {
      const G::Event& e = win.events()[i];
      if (e.type == G::EventType::Resize) {
        renderer.SetViewport(0, 0, e.width, e.height);
        scene.camera.aspect = static_cast<float>(e.width) / static_cast<float>(e.height);
      }
    }
    win.events().clear();

    teapot->rotation.y = angle;
    if (!renderer.BeginFrame()) break;
    scene.Draw();
    if (pixel_check && frames == 0) {
      unsigned char px[4] = { 0, 0, 0, 0 };
      if (!renderer.ReadPixels(400, 300, 1, 1, px)) {
        rg_cout << "graphics_teapot: --check ReadPixels failed\n";
        renderer.EndFrame();
        renderer.Shutdown();
        return 1;
      }
      rg_cout << "graphics_teapot: --check center pixel = "
              << to_string(static_cast<int>(px[0])).c_str() << ","
              << to_string(static_cast<int>(px[1])).c_str() << ","
              << to_string(static_cast<int>(px[2])).c_str() << "\n";
      if (px[0] < 60) {
        rg_cout << "graphics_teapot: --check FAILED (background at center)\n";
        renderer.EndFrame();
        renderer.Shutdown();
        return 1;
      }
    }
    renderer.EndFrame();

    angle += 0.6f;
    ++frames;
    if (frame_limit >= 0 && frames >= frame_limit) break;
  }

  renderer.Shutdown();
  rg_cout << "graphics_teapot: " << to_string(frames).c_str() << " frame(s) rendered\n";
  return 0;
}