/**
 * @file
 * @brief Full-stack пример: Entity World + Graphics-рендер + Sound.
 * Мир сущностей (GraphicsComponent/SoundComponent) отрисовывается через
 * World::Draw() (Scene+Camera), звук синхронизируется с позициями и
 * микшируется offline. В отличие от entity_world (консольная симуляция)
 * и scene_demo (чистая графика) — полный стек с рендером мира сущностей.
 * Headless: --frames=N под Xvfb.
 *
 * Сборка (из корня фреймворка):
 *   bash tests/modules-wip/{Kernel,Graphics,Sound,Entity}/build.sh
 *   echo fullstack_demo.rgset | ./bin/rgcmd
 * Запуск: ./fullstack_demo [--frames=N]
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>
#include <Rinegine/WIP/Graphics>
#include <Rinegine/WIP/Entity>
#include "sound_common.hpp"

namespace K = Rinegine::Kernel;
namespace G = Rinegine::Graphics;
namespace E = Rinegine::Entity;
namespace S = Rinegine::Sound;
namespace GL = Rinegine::Graphics::OpenGL;

namespace {
  /// Цветной куб (6 граней, 36 вершин) для Object3D.
  G::Mesh MakeCube(float s, K::vec4<float> color) {
    G::Mesh m;
    const K::vec3<float> v[8] = {
      { -s, -s, -s }, { s, -s, -s }, { s, s, -s }, { -s, s, -s },
      { -s, -s, s }, { s, -s, s }, { s, s, s }, { -s, s, s }
    };
    const int faces[6][4] = {
      { 0, 1, 2, 3 }, { 5, 4, 7, 6 }, { 4, 0, 3, 7 },
      { 1, 5, 6, 2 }, { 4, 5, 1, 0 }, { 3, 2, 6, 7 }
    };
    for (int f = 0; f < 6; ++f) {
      const int* q = faces[f];
      const int tris[6] = { q[0], q[1], q[2], q[0], q[2], q[3] };
      for (int k = 0; k < 6; ++k) {
        G::Vertex vert;
        vert.position = v[tris[k]];
        vert.color = color;
        vert.texcoord = K::vec2<float>(0, 0);
        m.vertices.push_back(vert);
      }
    }
    return m;
  }
}

int K::rg_main() {
  using namespace K;
  Debug::no_close();

  long frame_limit = 3;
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

  // Окно + OpenGL-бэкенд.
  Display* probe = XOpenDisplay(nullptr);
  if (!probe) {
    rg_cout << "fullstack_demo: no X display (run under Xvfb)\n";
    return 1;
  }
  XVisualInfo* vi = GL::ChooseVisual(probe, 0);
  XCloseDisplay(probe);
  if (!vi) return 1;
  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(640, 480);
  ws.name = "Rinegine full-stack";
  if (!win.init(ws, vi)) { XFree(vi); return 1; }
  XFree(vi);
  G::BackendInitParams p;
  p.native_display = win.native_display();
  p.native_window = win.native_window();
  p.width = 640; p.height = 480; p.vsync = false;
  if (!GL::Init(p)) return 1;

  // Мир сущностей: вращающийся куб + звуковой источник.
  E::World world;
  auto* cube = new E::Entity();
  cube->name = "cube";
  auto* obj = new G::Object3D();
  obj->geometry = MakeCube(0.4f, K::vec4<float>(0.9f, 0.5f, 0.2f, 1));
  cube->AddComponent(new E::GraphicsComponent(obj));
  world.Add(cube);

  static S::AudioClip clip = sound_common::MakeSine(48000, 440.0f, 4800, 0.5f);
  auto* emitter = new E::Entity();
  emitter->name = "emitter";
  emitter->solid = false;
  auto* gs = new S::GameSound(&clip);
  gs->spatial = true;
  emitter->AddComponent(new E::SoundComponent(gs));
  world.Add(emitter);

  world.scene.camera.position = { 0, 0, 3 };
  GL::SetMatrixMode(G::MatrixMode::Projection);
  GL::Perspective(60.0f, 640.0f / 480.0f, 0.1f, 100.0f);

  long frames = 0;
  float angle = 0;
  static float audio[256 * 2];
  while (!win.should_close()) {
    win.poll_events();
    win.events().clear();
    cube->transform.rotation = { angle * 0.7f, angle, 0 };
    emitter->transform.position = { 2.0f * __builtin_sinf(angle * 0.02f), 0, 0 };
    world.Update(0.016f);
    world.audio.Mix(audio, 256);

    GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0.05f, 0.06f, 0.1f, 1));
    GL::SetMatrixMode(G::MatrixMode::View);
    GL::LoadIdentity();
    world.Draw();
    GL::Present();

    angle += 1.0f;
    ++frames;
    if (frame_limit >= 0 && frames >= frame_limit) break;
  }

  GL::Shutdown();
  rg_cout << "fullstack_demo: " << frames << " frame(s), entities="
          << world.Count() << ", graphics=" << world.scene.Count()
          << ", sound=" << world.audio.Count() << "\n";
  return frames > 0 ? 0 : 1;
}
