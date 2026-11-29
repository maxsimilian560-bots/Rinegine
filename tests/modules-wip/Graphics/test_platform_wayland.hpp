/**
 * @file
 * @brief Сюит wayland: платформа Wayland под headless-weston.
 *
 * Требует WAYLAND_DISPLAY (run_tests.sh поднимает weston headless).
 * Размер окна задаёт композитор; fullscreen проверяется через configure.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace WL = Rinegine::Graphics::Wayland;

RGT_CASE(wayland, create_close) {
  WL::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(200, 150);
  s.name = "rg-wayland-test";
  RGT_REQUIRE(w.init(s)); // нужен WAYLAND_DISPLAY (weston)
  RGT_CHECK(w.is_init());
  RGT_CHECK(w.size().x > 0 && w.size().y > 0);
  RGT_CHECK(w.native_display() != nullptr);
  RGT_CHECK(w.native_window() != nullptr);
  RGT_CHECK(!w.should_close());
  w.close();
  RGT_CHECK(!w.is_init());
}

RGT_CASE(wayland, fullscreen_resize) {
  WL::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  RGT_REQUIRE(w.init(s));
  w.set_fullscreen(true);
  bool found = false;
  for (int i = 0; i < 100 && !found; ++i) {
    w.poll_events();
    for (size_t j = 0; j < w.events().size(); ++j) {
      const G::Event& e = w.events()[j];
      if (e.type == G::EventType::Resize && e.width >= 1000 && e.height >= 700)
        found = true;
    }
    if (!found) usleep(10000);
  }
  RGT_CHECK(found); // композитор выдал размер выхода (1280×1024)
  RGT_CHECK(w.size().x >= 1000);
}

RGT_CASE(wayland, resize_is_compositor_driven) {
  WL::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(120, 90);
  RGT_REQUIRE(w.init(s));
  const uint32_t before = w.size().x;
  w.resize(500, 500); // no-op в Wayland
  w.poll_events();
  RGT_CHECK(w.size().x == before);
}

RGT_CASE(wayland, title_and_poll) {
  WL::Window w;
  G::WindowSettings s;
  s.resolution = K::vec2<uint32_t>(100, 100);
  RGT_REQUIRE(w.init(s));
  w.set_title("changed-wayland-title");
  for (int i = 0; i < 5; ++i) w.poll_events();
  RGT_CHECK(w.is_init());
  RGT_CHECK(!w.should_close());
}