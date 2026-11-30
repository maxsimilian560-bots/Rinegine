#pragma once
/**
 * @file
 * @brief Платформа X11: реализация окна (Xlib).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

namespace Rinegine::Graphics::X11 {

  namespace detail {
    /// Motif-подсказки для borderless (без декораций).
    struct MotifHints {
      unsigned long flags;
      unsigned long functions;
      unsigned long decorations;
      long input_mode;
      unsigned long status;
    };
  }

  bool Window::init(const WindowSettings& settings, void* visual_info) {
    if (init_done) return true;
    // Xvfb иногда кратко отказывает в соединении — ретрай на границе системы.
    for (int attempt = 0; attempt < 5 && !display; ++attempt) {
      display = XOpenDisplay(nullptr);
      if (!display) usleep(100000);
    }
    if (!display) {
      RG_LOGPOST_ERROR(Kernel::String("X11::Window: XOpenDisplay failed (DISPLAY not set?)").c_str());
      return false;
    }
    const int screen = DefaultScreen(display);
    root = RootWindow(display, screen);
    XVisualInfo* vi = static_cast<XVisualInfo*>(visual_info);
    Visual* visual = vi ? vi->visual : DefaultVisual(display, screen);
    const int depth = vi ? vi->depth : DefaultDepth(display, screen);

    uint32_t w = settings.resolution.x;
    uint32_t h = settings.resolution.y;
    if (settings.type != WindowType::Windowed) {
      w = static_cast<uint32_t>(DisplayWidth(display, screen));
      h = static_cast<uint32_t>(DisplayHeight(display, screen));
    }

    Colormap cmap = XCreateColormap(display, root, visual, AllocNone);
    XSetWindowAttributes attrs{};
    attrs.colormap = cmap;
    attrs.background_pixel = 0;
    attrs.border_pixel = 0;
    attrs.event_mask = ExposureMask | StructureNotifyMask | KeyPressMask |
      KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    handle = XCreateWindow(display, root, 0, 0, w, h, 0, depth, InputOutput,
      visual, CWColormap | CWEventMask | CWBackPixel | CWBorderPixel, &attrs);
    if (!handle) {
      RG_LOGPOST_ERROR(Kernel::String("X11::Window: XCreateWindow failed").c_str());
      XCloseDisplay(display);
      display = nullptr;
      return false;
    }
    width = w;
    height = h;

    wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, handle, &wm_delete, 1);
    net_wm_state = XInternAtom(display, "_NET_WM_STATE", False);
    net_wm_state_fullscreen = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);

    title = settings.name;
    XStoreName(display, handle, title.c_str());
    XSetIconName(display, handle, title.c_str());

    if (settings.type == WindowType::Windowed) {
      // Центрирование на экране.
      const int x = (DisplayWidth(display, screen) - static_cast<int>(w)) / 2;
      const int y = (DisplayHeight(display, screen) - static_cast<int>(h)) / 2;
      XMoveWindow(display, handle, x, y);
    }
    else if (settings.type == WindowType::Borderless) {
      Atom motif = XInternAtom(display, "_MOTIF_WM_HINTS", False);
      detail::MotifHints hints{};
      hints.flags = 2; // MWM_HINTS_DECORATIONS
      hints.decorations = 0;
      XChangeProperty(display, handle, motif, motif, 32, PropModeReplace,
        reinterpret_cast<unsigned char*>(&hints), 5);
    }

    XMapWindow(display, handle);
    if (settings.type == WindowType::Fullscreen) {
      fullscreen = true;
      XClientMessageEvent ev{};
      ev.type = ClientMessage;
      ev.window = handle;
      ev.message_type = net_wm_state;
      ev.format = 32;
      ev.data.l[0] = 1; // _NET_WM_STATE_ADD
      ev.data.l[1] = static_cast<long>(net_wm_state_fullscreen);
      ev.data.l[2] = 1; // source: application
      XSendEvent(display, root, False,
        SubstructureNotifyMask | SubstructureRedirectMask,
        reinterpret_cast<XEvent*>(&ev));
    }
    XSync(display, False);
    init_done = true;
    return true;
  }

  void Window::close() {
    if (handle) {
      XDestroyWindow(display, handle);
      handle = 0;
    }
    if (display) {
      XCloseDisplay(display);
      display = nullptr;
    }
    init_done = false;
    close_requested = false;
    event_queue.clear();
  }

  Window::~Window() { close(); }

  bool Window::is_init() const { return init_done; }
  bool Window::should_close() const { return close_requested; }

  void Window::poll_events() {
    if (!init_done) return;
    while (XPending(display)) {
      XEvent ev;
      XNextEvent(display, &ev);
      Event out;
      switch (ev.type) {
        case ConfigureNotify:
          if (static_cast<uint32_t>(ev.xconfigure.width) != width ||
              static_cast<uint32_t>(ev.xconfigure.height) != height) {
            width = static_cast<uint32_t>(ev.xconfigure.width);
            height = static_cast<uint32_t>(ev.xconfigure.height);
            out.type = EventType::Resize;
            out.width = width;
            out.height = height;
            event_queue.push_back(out);
          }
          break;
        case ClientMessage:
          if (static_cast<Atom>(ev.xclient.data.l[0]) == wm_delete) {
            close_requested = true;
            out.type = EventType::Close;
            event_queue.push_back(out);
          }
          break;
        case KeyPress:
        case KeyRelease: {
          char buf[32];
          KeySym keysym = 0;
          XLookupString(&ev.xkey, buf, sizeof(buf), &keysym, nullptr);
          out.type = ev.type == KeyPress ? EventType::KeyDown : EventType::KeyUp;
          out.key = static_cast<uint32_t>(keysym);
          event_queue.push_back(out);
          break;
        }
        case MotionNotify:
          out.type = EventType::MouseMove;
          out.x = ev.xmotion.x;
          out.y = ev.xmotion.y;
          event_queue.push_back(out);
          break;
        case ButtonPress:
          if (ev.xbutton.button == 4 || ev.xbutton.button == 5) {
            out.type = EventType::Scroll;
            out.dy = ev.xbutton.button == 4 ? 1 : -1;
            out.x = ev.xbutton.x;
            out.y = ev.xbutton.y;
          }
          else {
            out.type = EventType::MouseButtonPress;
            out.button = ev.xbutton.button;
            out.x = ev.xbutton.x;
            out.y = ev.xbutton.y;
          }
          event_queue.push_back(out);
          break;
        case ButtonRelease:
          if (ev.xbutton.button != 4 && ev.xbutton.button != 5) {
            out.type = EventType::MouseButtonRelease;
            out.button = ev.xbutton.button;
            out.x = ev.xbutton.x;
            out.y = ev.xbutton.y;
            event_queue.push_back(out);
          }
          break;
        default:
          break;
      }
    }
  }

  Kernel::Array<Event>& Window::events() { return event_queue; }

  void* Window::native_display() { return display; }
  void* Window::native_window() {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(handle));
  }

  Kernel::vec2<uint32_t> Window::size() const { return { width, height }; }

  Kernel::vec2<int32_t> Window::cursor_position() const {
    if (!init_done) return { 0, 0 };
    ::Window root_ret = 0, child_ret = 0;
    int root_x = 0, root_y = 0, win_x = 0, win_y = 0;
    unsigned int mask = 0;
    XQueryPointer(display, root, &root_ret, &child_ret,
                  &root_x, &root_y, &win_x, &win_y, &mask);
    return { root_x, root_y };
  }

  void Window::set_title(const Kernel::String& new_title) {
    if (!init_done) return;
    title = new_title;
    XStoreName(display, handle, title.c_str());
    XFlush(display);
  }

  void Window::resize(uint32_t new_width, uint32_t new_height) {
    if (!init_done) return;
    XResizeWindow(display, handle, new_width, new_height);
    XFlush(display);
  }

  void Window::set_fullscreen(bool on) {
    if (!init_done || fullscreen == on) return;
    fullscreen = on;
    XClientMessageEvent ev{};
    ev.type = ClientMessage;
    ev.window = handle;
    ev.message_type = net_wm_state;
    ev.format = 32;
    ev.data.l[0] = on ? 1 : 0;
    ev.data.l[1] = static_cast<long>(net_wm_state_fullscreen);
    ev.data.l[2] = 1;
    XSendEvent(display, root, False,
      SubstructureNotifyMask | SubstructureRedirectMask,
      reinterpret_cast<XEvent*>(&ev));
    XFlush(display);
  }

  void Window::show() {
    if (init_done) { XMapWindow(display, handle); XFlush(display); }
  }
  void Window::hide() {
    if (init_done) { XUnmapWindow(display, handle); XFlush(display); }
  }

} // namespace Rinegine::Graphics::X11