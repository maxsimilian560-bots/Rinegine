/**
 * @file
 * @brief Системный пример: глобальное положение курсора через X11
 * (X11::Window::cursor_position, XQueryPointer) + события мыши окна.
 * Печатает координаты курсора несколько раз и выходит.
 *
 * Сборка (из корня фреймворка):
 *   echo /abs/linux-wkernel.rgset | ./bin/rgcmd
 *   echo /abs/linux-wgraphics.rgset | ./bin/rgcmd
 *   echo /abs/cursor_position.rgset | ./bin/rgcmd
 * Запуск: ./cursor_position [--frames=N] (N опросов, по умолчанию 10;
 * под Xvfb курсор обычно в (0,0)).
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Graphics>
#include <unistd.h>

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  long polls = 10;
  for (size_t i = 1; i < Main::Arguments.size(); ++i) {
    const String& a = Main::Arguments[i];
    if (a.starts_with("--frames=")) {
      long n = 0;
      for (size_t c = 9; c < a.size(); ++c) {
        if (a[c] < '0' || a[c] > '9') break;
        n = n * 10 + (a[c] - '0');
      }
      polls = n;
    }
  }

  G::X11::Window win;
  G::WindowSettings ws;
  ws.resolution = K::vec2<uint32_t>(320, 200);
  ws.name = "Rinegine cursor demo";
  if (!win.init(ws)) {
    rg_cout << "cursor_position: no X display (run under Xvfb or a desktop)\n";
    return 1;
  }

  for (long i = 0; i < polls && !win.should_close(); ++i) {
    win.poll_events();
    for (size_t e = 0; e < win.events().size(); ++e) {
      const G::Event& ev = win.events()[e];
      if (ev.type == G::EventType::MouseMove)
        rg_cout << "window mouse move: " << to_string(ev.x).c_str()
                << ", " << to_string(ev.y).c_str() << "\n";
    }
    win.events().clear();

    K::vec2<int32_t> pos = win.cursor_position();
    rg_cout << "cursor [" << to_string(i + 1).c_str() << "/" << to_string(polls).c_str()
            << "]: x=" << to_string(pos.x).c_str()
            << " y=" << to_string(pos.y).c_str() << "\n";
    rg_cout.flush();
    usleep(100000);
  }

  win.close();
  rg_cout << "cursor_position: done\n";
  return 0;
}