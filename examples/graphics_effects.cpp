/**
 * @file
 * @brief Пример высокого уровня Graphics: эффекты через объекты —
 * plasma (Sprite с динамической текстурой, UpdateFramePixels каждый кадр)
 * и stars (Object3D с перестраиваемой геометрией частиц). Scene + Camera
 * (орто), Renderer.
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wgraphics.rgset" | ./bin/rgcmd
 *   echo "$PWD/graphics_effects.rgset" | ./bin/rgcmd
 * Запуск: ./graphics_effects [--frames=N] [--effect=plasma|stars]
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Graphics>

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;

namespace {

  using K::vec2;
  using K::vec3;
  using K::vec4;

  constexpr uint32_t PlasmaSize = 128;

  /// Плазма: сумма синусов + радиальная волна, палитра через cos.
  void plasma_frame(unsigned char* px, float t) {
    for (uint32_t y = 0; y < PlasmaSize; ++y)
      for (uint32_t x = 0; x < PlasmaSize; ++x) {
        float fx = static_cast<float>(x), fy = static_cast<float>(y);
        float v = __builtin_sinf(fx / 16.0f + t)
                + __builtin_sinf(fy / 14.0f + t * 1.3f)
                + __builtin_sinf((fx + fy) / 26.0f + t * 0.7f)
                + __builtin_sinf(__builtin_sqrtf(fx * fx + fy * fy) / 9.0f - t);
        v = v * 0.25f;
        size_t o = (static_cast<size_t>(y) * PlasmaSize + x) * 4;
        px[o + 0] = static_cast<unsigned char>(127.0f + 120.0f * __builtin_cosf(3.0f * v));
        px[o + 1] = static_cast<unsigned char>(127.0f + 120.0f * __builtin_cosf(3.0f * v + 2.1f));
        px[o + 2] = static_cast<unsigned char>(127.0f + 120.0f * __builtin_cosf(3.0f * v + 4.2f));
        px[o + 3] = 255;
      }
  }

  struct Star {
    vec3<float> pos;
    float speed;
  };

  unsigned& rng_state() { static unsigned s = 987654321u; return s; }
  float rnd() {
    rng_state() = rng_state() * 1103515245u + 12345u;
    return static_cast<float>((rng_state() >> 8) & 0xFFFFFF) / 16777216.0f;
  }
  void respawn(Star& s) {
    s.pos = vec3<float>(rnd() * 2.0f - 1.0f, rnd() * 2.0f - 1.0f, rnd() * 0.9f + 0.1f);
    s.speed = 0.004f + rnd() * 0.01f;
  }

} // namespace

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  long frame_limit = -1;
  bool stars_mode = false;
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
    else if (a == "--effect=stars") {
      stars_mode = true;
    }
  }

  Display* probe = XOpenDisplay(nullptr);
  if (!probe) {
    rg_cout << "graphics_effects: no X display (run under Xvfb or a desktop)\n";
    return 1;
  }
  XVisualInfo* vi = G::OpenGL::ChooseVisual(probe, 0);
  XCloseDisplay(probe);
  if (!vi) return 1;

  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(640, 480);
  ws.name = stars_mode ? "Rinegine effects: stars (objects)" : "Rinegine effects: plasma (objects)";
  if (!win.init(ws, vi)) { XFree(vi); return 1; }
  XFree(vi);

  G::BackendInitParams p;
  p.native_display = win.native_display();
  p.native_window = win.native_window();
  p.width = 640;
  p.height = 480;
  p.vsync = true;
  G::Renderer& renderer = G::GetRenderer();
  if (!renderer.Init(G::Api::OpenGL, p)) return 1;

  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Ortho;
  scene.camera.position = K::vec3<float>(0, 0, 5);
  scene.Add(new G::Background(K::vec4<float>(0.02f, 0.02f, 0.05f, 1)));

  // Plasma: спрайт 2×2 с динамической текстурой 128×128.
  unsigned char pixels[PlasmaSize * PlasmaSize * 4];
  plasma_frame(pixels, 0);
  G::Sprite* plasma = nullptr;
  if (!stars_mode) {
    G::TextureDesc desc;
    desc.width = PlasmaSize;
    desc.height = PlasmaSize;
    desc.format = G::TextureFormat::RGBA8;
    desc.pixels = pixels;
    desc.linear_filter = true;
    plasma = new G::Sprite();
    plasma->size = K::vec2<float>(2, 2);
    plasma->AddFrame(desc);
    scene.Add(plasma);
  }

  // Stars: Object3D, геометрия перестраивается каждый кадр.
  constexpr size_t StarCount = 220;
  Star stars[StarCount];
  for (size_t i = 0; i < StarCount; ++i) respawn(stars[i]);
  G::Object3D* star_obj = nullptr;
  if (stars_mode) {
    star_obj = new G::Object3D();
    scene.Add(star_obj);
  }

  float t = 0;
  long frames = 0;
  while (!win.should_close()) {
    win.poll_events();
    for (size_t i = 0; i < win.events().size(); ++i) {
      const G::Event& e = win.events()[i];
      if (e.type == G::EventType::Resize)
        renderer.SetViewport(0, 0, e.width, e.height);
    }
    win.events().clear();

    if (!stars_mode) {
      plasma_frame(pixels, t);
      plasma->UpdateFramePixels(0, pixels);
    }
    else {
      star_obj->geometry.vertices.resize(0);
      for (size_t i = 0; i < StarCount; ++i) {
        Star& s = stars[i];
        s.pos.z -= s.speed;
        if (s.pos.z <= 0.05f) respawn(s);
        float inv = 0.35f / s.pos.z;
        float x = s.pos.x * inv, y = s.pos.y * inv;
        if (x < -1.2f || x > 1.2f || y < -1.2f || y > 1.2f) { respawn(s); continue; }
        float r = 0.004f * inv + 0.002f;
        float b = 1.0f - s.pos.z;
        vec4<float> col(b, b, 1.0f * b + 0.15f, 1);
        G::Vertex v;
        v.color = col;
        v.texcoord = vec2<float>(0, 0);
        v.position = vec3<float>(x, y + r, 0);
        star_obj->geometry.vertices.push_back(v);
        v.position = vec3<float>(x - r, y - r, 0);
        star_obj->geometry.vertices.push_back(v);
        v.position = vec3<float>(x + r, y - r, 0);
        star_obj->geometry.vertices.push_back(v);
      }
    }

    if (!renderer.BeginFrame()) break;
    scene.Draw();
    renderer.EndFrame();

    t += 0.05f;
    ++frames;
    if (frame_limit >= 0 && frames >= frame_limit) break;
  }

  renderer.Shutdown();
  rg_cout << "graphics_effects: " << to_string(frames).c_str()
          << " frame(s) rendered (" << (stars_mode ? "stars" : "plasma") << ", objects)\n";
  return 0;
}