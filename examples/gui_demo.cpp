/**
 * @file
 * @brief Пример GUI-крепления (перенос LINK_GUI_TYPE из 0.2.1): сцена с
 * 3D-чайником и GUI-объектами, закреплёнными к углам/краям экрана
 * (GuiLink + GuiMatrix + GUI-проход Scene). Отдельная GUI-матрица не
 * зависит от 3D-камеры и переживает resize.
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wgraphics.rgset" | ./bin/rgcmd
 *   echo "$PWD/gui_demo.rgset" | ./bin/rgcmd
 * Запуск: ./gui_demo [--frames=N] [--api=opengl|vulkan] [--check]
 *   --check: readback угла (LeftTop-спрайт) и центра (чайник) с учётом
 *   origin бэкенда (GL снизу-слева, Vulkan сверху-слева).
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include "teapot_geometry.hpp"

namespace {

  G::Sprite* CornerSprite(G::GuiLink link, float x, float y,
                          unsigned char r, unsigned char g, unsigned char b) {
    unsigned char px[4 * 4 * 4];
    for (size_t i = 0; i < 16; ++i) {
      px[i * 4] = r; px[i * 4 + 1] = g; px[i * 4 + 2] = b; px[i * 4 + 3] = 255;
    }
    G::TextureDesc d;
    d.width = 4; d.height = 4; d.format = G::TextureFormat::RGBA8; d.pixels = px;
    d.linear_filter = false;
    G::Sprite* s = new G::Sprite();
    s->gui_link = link;
    s->position = K::vec3<float>(x, y, 0);
    s->size = K::vec2<float>(0.3f, 0.3f);
    s->AddFrame(d);
    return s;
  }

} // namespace

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  long frame_limit = 60;
  bool pixel_check = false;
  bool use_vk = false;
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
    else if (a == "--api=vulkan") {
      use_vk = true;
    }
  }

  Display* probe = XOpenDisplay(nullptr);
  if (!probe) {
    rg_cout << "gui_demo: no X display (run under Xvfb or a desktop)\n";
    return 1;
  }
  XVisualInfo* vi = G::OpenGL::ChooseVisual(probe, 0);
  XCloseDisplay(probe);
  if (!vi) return 1;

  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(800, 600);
  ws.name = "Rinegine GUI demo (edge anchors)";
  if (!win.init(ws, vi)) { XFree(vi); return 1; }
  XFree(vi);

  G::BackendInitParams p;
  p.native_display = win.native_display();
  p.native_window = win.native_window();
  p.width = 800;
  p.height = 600;
  p.vsync = true;
  G::Renderer& renderer = G::GetRenderer();
  if (!renderer.Init(use_vk ? G::Api::Vulkan : G::Api::OpenGL, p)) return 1;

  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Perspective;
  scene.camera.position = K::vec3<float>(0, 0.75f, 4.5f);
  scene.camera.fovy = 45.0f;
  scene.camera.aspect = 800.0f / 600.0f;
  scene.Add(new G::Background(K::vec4<float>(0.07f, 0.09f, 0.14f, 1)));
  G::MeshObject* teapot = new G::MeshObject(build_teapot());
  scene.Add(teapot);

  // GUI: четыре угла + лейбл сверху по центру.
  scene.Add(CornerSprite(G::GuiLink::LeftTop, 0.2f, -0.2f, 255, 60, 60));
  scene.Add(CornerSprite(G::GuiLink::RightTop, -0.2f, -0.2f, 60, 255, 60));
  scene.Add(CornerSprite(G::GuiLink::LeftBottom, 0.2f, 0.2f, 60, 60, 255));
  scene.Add(CornerSprite(G::GuiLink::RightBottom, -0.2f, 0.2f, 255, 255, 60));
  G::Text* label = new G::Text(K::String("Rinegine GUI anchors"));
  label->gui_link = G::GuiLink::CenterTop;
  label->position = K::vec3<float>(-0.55f, -0.08f, 0);
  label->pixel_height = 24;
  label->text_scale = 0.004f;
  label->color = K::vec4<float>(1, 1, 1, 1);
  scene.Add(label);

  float angle = 0;
  long frames = 0;
  while (!win.should_close()) {
    win.poll_events();
    for (size_t i = 0; i < win.events().size(); ++i) {
      const G::Event& e = win.events()[i];
      if (e.type == G::EventType::Resize) {
        renderer.SetSurfaceSize(e.width, e.height);
        scene.camera.aspect = static_cast<float>(e.width) / static_cast<float>(e.height);
      }
    }
    win.events().clear();

    teapot->rotation.y = angle;
    if (!renderer.BeginFrame()) break;
    scene.Draw();
    if (pixel_check && (frames == 0 || frames == 1)) {
      // Один readback на кадр (Vulkan ReadPixels завершает кадр):
      // кадр 0 — угол (LeftTop-спрайт), кадр 1 — центр (чайник).
      // GL origin снизу-слева → угол (50,550); Vulkan сверху-слева → (50,50).
      unsigned char px[4] = { 0, 0, 0, 0 };
      bool corner_frame = frames == 0;
      int px_x = corner_frame ? 50 : 400;
      int px_y = corner_frame ? (use_vk ? 50 : 550) : 300;
      if (!renderer.ReadPixels(px_x, px_y, 1, 1, px)) {
        rg_cout << "gui_demo: --check ReadPixels failed\n";
        renderer.EndFrame();
        renderer.Shutdown();
        return 1;
      }
      rg_cout << "gui_demo: --check [" << G::ApiName(renderer.CurrentApi())
              << "] " << (corner_frame ? "corner" : "center") << "="
              << to_string(static_cast<int>(px[0])).c_str() << ","
              << to_string(static_cast<int>(px[1])).c_str() << ","
              << to_string(static_cast<int>(px[2])).c_str() << "\n";
      bool ok = corner_frame ? (px[0] > 200 && px[1] < 120) : (px[0] > 60);
      if (!ok) {
        rg_cout << "gui_demo: --check FAILED (anchor or teapot missing)\n";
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
  rg_cout << "gui_demo: " << to_string(frames).c_str() << " frame(s) rendered ("
          << G::ApiName(renderer.CurrentApi()) << ")\n";
  return 0;
}