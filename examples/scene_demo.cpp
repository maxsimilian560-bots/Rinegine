/**
 * @file
 * @brief Пример высокого уровня Graphics: сцена из объектов (фон, чайник
 * MeshObject, спрайт-шахматка, текст-лейбл) + RUNTIME-переключение бэкенда
 * OpenGL↔Vulkan на границе кадра (Scene::SwitchBackend, авто-пересоздание
 * текстур/шрифтов). Лейбл показывает текущий API.
 *
 * --frames=N  всего кадров (по умолчанию 90); переключение каждые 30.
 * --check     после каждого переключения readback центрального пикселя
 *             (чайник должен покрывать центр в обоих бэкендах).
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wgraphics.rgset" | ./bin/rgcmd
 *   echo "$PWD/scene_demo.rgset" | ./bin/rgcmd
 * Запуск: ./scene_demo [--frames=N] [--check] (под Xvfb для headless).
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include "teapot_geometry.hpp"

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  long frame_limit = 90;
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
    rg_cout << "scene_demo: no X display (run under Xvfb or a desktop)\n";
    return 1;
  }
  XVisualInfo* vi = G::OpenGL::ChooseVisual(probe, 0);
  XCloseDisplay(probe);
  if (!vi) return 1;

  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(800, 600);
  ws.name = "Rinegine scene demo (runtime API switch)";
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

  // 3D-сцена: фон + чайник + спрайт-шахматка.
  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Perspective;
  scene.camera.position = K::vec3<float>(0, 0.75f, 4.5f);
  scene.camera.fovy = 45.0f;
  scene.camera.aspect = 800.0f / 600.0f;
  scene.Add(new G::Background(K::vec4<float>(0.07f, 0.09f, 0.14f, 1)));
  G::MeshObject* teapot = new G::MeshObject(build_teapot());
  scene.Add(teapot);

  unsigned char checker[8 * 8 * 4];
  for (size_t y = 0; y < 8; ++y)
    for (size_t x = 0; x < 8; ++x) {
      unsigned char c = ((x + y) % 2) ? 230 : 40;
      size_t o = (y * 8 + x) * 4;
      checker[o] = c; checker[o + 1] = c; checker[o + 2] = c; checker[o + 3] = 255;
    }
  G::TextureDesc cd;
  cd.width = 8; cd.height = 8; cd.format = G::TextureFormat::RGBA8;
  cd.pixels = checker; cd.linear_filter = false;
  G::Sprite* sprite = new G::Sprite();
  sprite->size = K::vec2<float>(0.9f, 0.9f);
  sprite->position = K::vec3<float>(-2.3f, 0.2f, 0);
  sprite->AddFrame(cd);
  scene.Add(sprite);

  // UI-сцена: орто-камера в пикселях, лейбл текущего API.
  G::Scene ui;
  ui.camera.mode = G::Camera::Mode::Ortho;
  ui.camera.ortho_left = 0; ui.camera.ortho_right = 800;
  ui.camera.ortho_bottom = 0; ui.camera.ortho_top = 600;
  ui.camera.position = K::vec3<float>(0, 0, 5);
  G::Text* label = new G::Text(K::String("API: OpenGL"));
  label->position = K::vec3<float>(12, 560, 0);
  label->pixel_height = 28;
  label->color = K::vec4<float>(1, 1, 1, 1);
  ui.Add(label);

  long frames = 0;
  int switches = 0;
  float angle = 0;
  const long switch_every = 30;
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

    // Переключение API на границе кадра (кадр закрыт).
    if (frames > 0 && frames % switch_every == 0) {
      G::Api next = renderer.CurrentApi() == G::Api::OpenGL ? G::Api::Vulkan : G::Api::OpenGL;
      if (!scene.SwitchBackend(next)) {
        rg_cout << "scene_demo: SwitchBackend failed\n";
        renderer.Shutdown();
        return 1;
      }
      ++switches;
      label->content = String("API: ") + G::ApiName(renderer.CurrentApi());
      rg_cout << "scene_demo: switched to " << G::ApiName(renderer.CurrentApi())
              << " (resources recreated)\n";
    }

    teapot->rotation.y = angle;
    if (!renderer.BeginFrame()) break;
    scene.Draw();
    ui.Draw();
    if (pixel_check && frames > 0 && frames % switch_every == 0) {
      unsigned char px[4] = { 0, 0, 0, 0 };
      if (!renderer.ReadPixels(400, 300, 1, 1, px)) {
        rg_cout << "scene_demo: --check ReadPixels failed\n";
        renderer.EndFrame();
        renderer.Shutdown();
        return 1;
      }
      rg_cout << "scene_demo: --check [" << G::ApiName(renderer.CurrentApi())
              << "] center pixel = " << to_string(static_cast<int>(px[0])).c_str()
              << "," << to_string(static_cast<int>(px[1])).c_str()
              << "," << to_string(static_cast<int>(px[2])).c_str() << "\n";
      if (px[0] < 60) {
        rg_cout << "scene_demo: --check FAILED (background at center)\n";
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
  rg_cout << "scene_demo: " << to_string(frames).c_str() << " frame(s), "
          << to_string(switches).c_str() << " backend switch(es)\n";
  return 0;
}