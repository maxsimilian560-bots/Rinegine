/**
 * @file
 * @brief Сюит x11: платформенный слой X11 под Xvfb — создание окна,
 * события (resize/close/key/mouse), заголовок, интеграция с OpenGL.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace X11 = Rinegine::Graphics::X11;
namespace GL = Rinegine::Graphics::OpenGL;

RGT_CASE(x11, create_close) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(200, 150);
  s.name = "rg-x11-test";
  RGT_REQUIRE(w.init(s));
  RGT_CHECK(w.is_init());
  RGT_CHECK(w.size().x == 200 && w.size().y == 150);
  RGT_CHECK(w.native_display() != nullptr);
  RGT_CHECK(w.native_window() != nullptr);
  RGT_CHECK(!w.should_close());
  w.close();
  RGT_CHECK(!w.is_init());
}

RGT_CASE(x11, show_hide) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(120, 90);
  RGT_REQUIRE(w.init(s));
  w.show();
  RGT_CHECK(w.is_init());
  w.hide();
  w.show();
  RGT_CHECK(w.is_init());
  w.close();
  RGT_CHECK(!w.is_init());
}

RGT_CASE(x11, resize_event) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(200, 150);
  RGT_REQUIRE(w.init(s));
  w.resize(300, 200);
  XSync(static_cast<Display*>(w.native_display()), False);
  w.poll_events();
  bool found = false;
  for (size_t i = 0; i < w.events().size(); ++i) {
    const G::Event& e = w.events()[i];
    if (e.type == G::EventType::Resize && e.width == 300 && e.height == 200)
      found = true;
  }
  RGT_CHECK(found);
  RGT_CHECK(w.size().x == 300 && w.size().y == 200);
}

RGT_CASE(x11, close_event) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  RGT_REQUIRE(w.init(s));
  Display* d = static_cast<Display*>(w.native_display());
  ::Window handle = static_cast<::Window>(reinterpret_cast<uintptr_t>(w.native_window()));
  Atom wm_delete = XInternAtom(d, "WM_DELETE_WINDOW", False);
  XEvent ev{};
  ev.xclient.type = ClientMessage;
  ev.xclient.window = handle;
  ev.xclient.message_type = XInternAtom(d, "WM_PROTOCOLS", False);
  ev.xclient.format = 32;
  ev.xclient.data.l[0] = static_cast<long>(wm_delete);
  ev.xclient.data.l[1] = CurrentTime;
  XSendEvent(d, handle, False, NoEventMask, &ev);
  XSync(d, False);
  w.poll_events();
  RGT_CHECK(w.should_close());
  bool found = false;
  for (size_t i = 0; i < w.events().size(); ++i)
    if (w.events()[i].type == G::EventType::Close) found = true;
  RGT_CHECK(found);
}

RGT_CASE(x11, key_event) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  RGT_REQUIRE(w.init(s));
  Display* d = static_cast<Display*>(w.native_display());
  ::Window handle = static_cast<::Window>(reinterpret_cast<uintptr_t>(w.native_window()));
  XEvent ev{};
  ev.xkey.type = KeyPress;
  ev.xkey.window = handle;
  ev.xkey.root = DefaultRootWindow(d);
  ev.xkey.time = CurrentTime;
  ev.xkey.keycode = XKeysymToKeycode(d, XK_a);
  ev.xkey.same_screen = True;
  XSendEvent(d, handle, True, KeyPressMask, &ev);
  XSync(d, False);
  w.poll_events();
  bool found = false;
  for (size_t i = 0; i < w.events().size(); ++i) {
    const G::Event& e = w.events()[i];
    if (e.type == G::EventType::KeyDown && e.key == XK_a) found = true;
  }
  RGT_CHECK(found);
}

RGT_CASE(x11, mouse_event) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  RGT_REQUIRE(w.init(s));
  Display* d = static_cast<Display*>(w.native_display());
  ::Window handle = static_cast<::Window>(reinterpret_cast<uintptr_t>(w.native_window()));
  XEvent ev{};
  ev.xmotion.type = MotionNotify;
  ev.xmotion.window = handle;
  ev.xmotion.root = DefaultRootWindow(d);
  ev.xmotion.time = CurrentTime;
  ev.xmotion.x = 10;
  ev.xmotion.y = 20;
  ev.xmotion.same_screen = True;
  XSendEvent(d, handle, True, PointerMotionMask, &ev);
  XSync(d, False);
  w.poll_events();
  bool found = false;
  for (size_t i = 0; i < w.events().size(); ++i) {
    const G::Event& e = w.events()[i];
    if (e.type == G::EventType::MouseMove && e.x == 10 && e.y == 20) found = true;
  }
  RGT_CHECK(found);
}

RGT_CASE(x11, title) {
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  s.name = "initial-title";
  RGT_REQUIRE(w.init(s));
  w.set_title("changed-title");
  Display* d = static_cast<Display*>(w.native_display());
  ::Window handle = static_cast<::Window>(reinterpret_cast<uintptr_t>(w.native_window()));
  char* name = nullptr;
  RGT_REQUIRE(XFetchName(d, handle, &name) != 0);
  RGT_CHECK(K::String(name) == "changed-title");
  XFree(name);
}

RGT_CASE(x11, cursor_position) {
  X11::Window uninit;
  RGT_CHECK(uninit.cursor_position().x == 0 && uninit.cursor_position().y == 0);
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  RGT_REQUIRE(w.init(s));
  Display* d = static_cast<Display*>(w.native_display());
  XWarpPointer(d, None, DefaultRootWindow(d), 0, 0, 0, 0, 50, 40);
  XSync(d, False);
  K::vec2<int32_t> pos = w.cursor_position();
  RGT_CHECK(pos.x == 50 && pos.y == 40);
  XWarpPointer(d, None, DefaultRootWindow(d), 0, 0, 0, 0, 7, 9);
  XSync(d, False);
  pos = w.cursor_position();
  RGT_CHECK(pos.x == 7 && pos.y == 9);
}

RGT_CASE(x11, opengl_integration) {
  // Полная цепь: платформа X11 → визуал OpenGL → контекст → рендер → readback.
  Display* probe = nullptr;
  for (int attempt = 0; attempt < 5 && !probe; ++attempt) {
    probe = XOpenDisplay(nullptr);
    if (!probe) usleep(100000);
  }
  RGT_REQUIRE(probe != nullptr);
  XVisualInfo* vi = GL::ChooseVisual(probe, 0);
  RGT_REQUIRE(vi != nullptr);
  X11::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(64, 64);
  s.name = "rg-integration";
  RGT_REQUIRE(w.init(s, vi));
  XFree(vi);
  XCloseDisplay(probe);

  G::BackendInitParams p;
  p.native_display = w.native_display();
  p.native_window = w.native_window();
  p.width = 64;
  p.height = 64;
  p.gl_version = 330;
  p.vsync = false;
  RGT_REQUIRE(GL::Init(p));
  GL::SetMatrixMode(G::MatrixMode::Projection);
  GL::Ortho(-1, 1, -1, 1, -1, 1);
  GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 1, 1));
  BYTE px[4] = { 0, 0, 0, 0 };
  RGT_REQUIRE(GL::ReadPixels(32, 32, 1, 1, px));
  RGT_CHECK(px[2] == 255); // синий
  GL::Shutdown();
}