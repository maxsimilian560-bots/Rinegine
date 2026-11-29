#pragma once
/**
 * @file
 * @brief Платформа Wayland: реализация окна (wl_surface + xdg-shell).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#include <xkbcommon/xkbcommon.h>
#include <sys/mman.h>
#include <poll.h>
#include <unistd.h>

// Сгенерированный код xdg-shell (wayland-scanner private-code).
#include "xdg-shell-code.h"

namespace Rinegine::Graphics::Wayland {
  namespace detail {

    static Window* Self(void* data) { return static_cast<Window*>(data); }

    // --- xdg_wm_base ---
    static void wm_ping(void*, xdg_wm_base* base, uint32_t serial) {
      xdg_wm_base_pong(base, serial);
    }
    static const xdg_wm_base_listener wm_listener = { wm_ping };

    // --- xdg_surface ---
    static void xdg_configure(void* data, xdg_surface* surf, uint32_t serial) {
      xdg_surface_ack_configure(surf, serial);
      Self(data)->on_configure(serial, 0, 0);
    }
    static const xdg_surface_listener xdg_listener = { xdg_configure };

    // --- xdg_toplevel ---
    static void toplevel_configure(void* data, xdg_toplevel*, int32_t w, int32_t h, wl_array*) {
      Self(data)->on_configure(0, w, h);
    }
    static void toplevel_close(void* data, xdg_toplevel*) {
      Self(data)->on_close();
    }
    static const xdg_toplevel_listener toplevel_listener = { toplevel_configure, toplevel_close };

    // --- pointer ---
    static void pointer_enter(void*, wl_pointer*, uint32_t, wl_surface*, wl_fixed_t, wl_fixed_t) {}
    static void pointer_leave(void*, wl_pointer*, uint32_t, wl_surface*) {}
    static void pointer_motion(void* data, wl_pointer*, uint32_t, wl_fixed_t x, wl_fixed_t y) {
      Self(data)->on_pointer_motion(wl_fixed_to_int(x), wl_fixed_to_int(y));
    }
    static void pointer_button(void* data, wl_pointer*, uint32_t, uint32_t, uint32_t button, uint32_t state) {
      Self(data)->on_pointer_button(button, state == WL_POINTER_BUTTON_STATE_PRESSED);
    }
    static void pointer_axis(void* data, wl_pointer*, uint32_t, uint32_t axis, wl_fixed_t value) {
      if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL)
        Self(data)->on_pointer_axis(wl_fixed_to_double(value));
    }
    static void pointer_frame(void*, wl_pointer*) {}
    static void pointer_axis_source(void*, wl_pointer*, uint32_t) {}
    static void pointer_axis_stop(void*, wl_pointer*, uint32_t, uint32_t) {}
    static void pointer_axis_discrete(void*, wl_pointer*, uint32_t, int32_t) {}
    static const wl_pointer_listener pointer_listener = {
      pointer_enter, pointer_leave, pointer_motion, pointer_button,
      pointer_axis, pointer_frame, pointer_axis_source, pointer_axis_stop,
      pointer_axis_discrete
    };

    // --- keyboard ---
    static void keyboard_keymap(void* data, wl_keyboard*, uint32_t format, int32_t fd, uint32_t size) {
      if (format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1)
        Self(data)->on_keymap(fd, size);
      else
        ::close(fd);
    }
    static void keyboard_enter(void*, wl_keyboard*, uint32_t, wl_surface*, wl_array*) {}
    static void keyboard_leave(void*, wl_keyboard*, uint32_t, wl_surface*) {}
    static void keyboard_key(void* data, wl_keyboard*, uint32_t, uint32_t, uint32_t key, uint32_t state) {
      Self(data)->on_key(key, state == WL_KEYBOARD_KEY_STATE_PRESSED);
    }
    static void keyboard_modifiers(void* data, wl_keyboard*, uint32_t, uint32_t depressed,
                                   uint32_t latched, uint32_t locked, uint32_t group) {
      Self(data)->on_modifiers(depressed, latched, locked, group);
    }
    static void keyboard_repeat_info(void*, wl_keyboard*, int32_t, int32_t) {}
    static const wl_keyboard_listener keyboard_listener = {
      keyboard_keymap, keyboard_enter, keyboard_leave, keyboard_key,
      keyboard_modifiers, keyboard_repeat_info
    };

    // --- seat ---
    static void seat_capabilities(void* data, wl_seat*, uint32_t caps) {
      Self(data)->on_seat_capabilities(caps);
    }
    static void seat_name(void*, wl_seat*, const char*) {}
    static const wl_seat_listener seat_listener = { seat_capabilities, seat_name };

  } // namespace detail

  bool Window::init(const WindowSettings& settings, void*) {
    if (init_done) return true;
    for (int attempt = 0; attempt < 5 && !display; ++attempt) {
      display = wl_display_connect(nullptr);
      if (!display) usleep(100000);
    }
    if (!display) {
      RG_LOGPOST_ERROR(Kernel::String("Wayland::Window: wl_display_connect failed (WAYLAND_DISPLAY not set?)").c_str());
      return false;
    }

    // Реестр: привязка через лямбду-колбэк с захватом this.
    struct BindData { Window* self; } bind_data{ this };
    const wl_registry_listener binder = {
      [](void* data, wl_registry* reg, uint32_t name, const char* interface, uint32_t version) {
        Window* w = static_cast<BindData*>(data)->self;
        const Kernel::String iface(interface);
        if (iface == "wl_compositor")
          w->compositor = static_cast<wl_compositor*>(
            wl_registry_bind(reg, name, &wl_compositor_interface, version < 4 ? version : 4));
        else if (iface == "xdg_wm_base")
          w->wm_base = static_cast<xdg_wm_base*>(
            wl_registry_bind(reg, name, &xdg_wm_base_interface, version < 2 ? version : 2));
        else if (iface == "wl_seat")
          w->seat = static_cast<wl_seat*>(
            wl_registry_bind(reg, name, &wl_seat_interface, version < 5 ? version : 5));
      },
      [](void*, wl_registry*, uint32_t) {}
    };
    registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &binder, &bind_data);
    wl_display_roundtrip(display);
    if (!compositor || !wm_base) {
      RG_LOGPOST_ERROR(Kernel::String("Wayland::Window: compositor/xdg_wm_base not available").c_str());
      close();
      return false;
    }
    xdg_wm_base_add_listener(wm_base, &detail::wm_listener, this);
    if (seat) wl_seat_add_listener(seat, &detail::seat_listener, this);

    surface = wl_compositor_create_surface(compositor);
    xdg_surf = xdg_wm_base_get_xdg_surface(wm_base, surface);
    xdg_surface_add_listener(xdg_surf, &detail::xdg_listener, this);
    toplevel = xdg_surface_get_toplevel(xdg_surf);
    xdg_toplevel_add_listener(toplevel, &detail::toplevel_listener, this);
    title = settings.name;
    xdg_toplevel_set_title(toplevel, title.c_str());
    xdg_toplevel_set_app_id(toplevel, "rinegine");
    width = settings.resolution.x;
    height = settings.resolution.y;
    wl_surface_commit(surface);
    wl_display_roundtrip(display);

    // Ждём первый configure (композитор задаёт размер).
    for (int i = 0; i < 50 && !configured; ++i) {
      wl_display_dispatch_pending(display);
      wl_display_roundtrip(display);
    }
    init_done = true;
    return true;
  }

  void Window::close() {
    if (toplevel) { xdg_toplevel_destroy(toplevel); toplevel = nullptr; }
    if (xdg_surf) { xdg_surface_destroy(xdg_surf); xdg_surf = nullptr; }
    if (surface) { wl_surface_destroy(surface); surface = nullptr; }
    if (pointer) { wl_pointer_destroy(pointer); pointer = nullptr; }
    if (keyboard) { wl_keyboard_destroy(keyboard); keyboard = nullptr; }
    if (seat) { wl_seat_destroy(seat); seat = nullptr; }
    if (wm_base) { xdg_wm_base_destroy(wm_base); wm_base = nullptr; }
    if (compositor) { wl_compositor_destroy(compositor); compositor = nullptr; }
    if (registry) { wl_registry_destroy(registry); registry = nullptr; }
    if (xkb_state_ptr) { xkb_state_unref(static_cast<struct xkb_state*>(xkb_state_ptr)); xkb_state_ptr = nullptr; }
    if (xkb_map_ptr) { xkb_keymap_unref(static_cast<xkb_keymap*>(xkb_map_ptr)); xkb_map_ptr = nullptr; }
    if (xkb_ctx_ptr) { xkb_context_unref(static_cast<xkb_context*>(xkb_ctx_ptr)); xkb_ctx_ptr = nullptr; }
    if (display) { wl_display_disconnect(display); display = nullptr; }
    init_done = false;
    close_requested = false;
    configured = false;
    event_queue.clear();
  }

  Window::~Window() { close(); }

  bool Window::is_init() const { return init_done; }
  bool Window::should_close() const { return close_requested; }

  void Window::poll_events() {
    if (!init_done) return;
    // Неблокирующее чтение: poll(0) проверяет готовность fd, иначе
    // wl_display_read_events заблокировался бы в ожидании событий.
    wl_display_dispatch_pending(display);
    struct pollfd pfd;
    pfd.fd = wl_display_get_fd(display);
    pfd.events = POLLIN;
    pfd.revents = 0;
    if (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
      if (wl_display_prepare_read(display) == 0) {
        wl_display_read_events(display);
        wl_display_dispatch_pending(display);
      }
      else {
        wl_display_dispatch_pending(display);
      }
    }
    wl_display_flush(display);
  }

  Kernel::Array<Event>& Window::events() { return event_queue; }

  void* Window::native_display() { return display; }
  void* Window::native_window() { return surface; }

  Kernel::vec2<uint32_t> Window::size() const { return { width, height }; }

  void Window::set_title(const Kernel::String& new_title) {
    if (!init_done) return;
    title = new_title;
    xdg_toplevel_set_title(toplevel, title.c_str());
    wl_surface_commit(surface);
    wl_display_flush(display);
  }

  void Window::resize(uint32_t, uint32_t) {
    // Wayland: размер задаёт композитор; клиентский resize невозможен.
  }

  void Window::set_fullscreen(bool on) {
    if (!init_done) return;
    if (on) xdg_toplevel_set_fullscreen(toplevel, nullptr);
    else xdg_toplevel_unset_fullscreen(toplevel);
    wl_surface_commit(surface);
    wl_display_flush(display);
  }

  void Window::show() {
    if (!init_done) return;
    wl_surface_commit(surface);
    wl_display_flush(display);
  }
  void Window::hide() {
    if (!init_done) return;
    wl_surface_attach(surface, nullptr, 0, 0);
    wl_surface_commit(surface);
    wl_display_flush(display);
  }

  void Window::on_configure(uint32_t, int32_t w, int32_t h) {
    configured = true;
    if (w > 0 && h > 0 &&
        (static_cast<uint32_t>(w) != width || static_cast<uint32_t>(h) != height)) {
      width = static_cast<uint32_t>(w);
      height = static_cast<uint32_t>(h);
      Event ev;
      ev.type = EventType::Resize;
      ev.width = width;
      ev.height = height;
      event_queue.push_back(ev);
    }
  }

  void Window::on_close() {
    close_requested = true;
    Event ev;
    ev.type = EventType::Close;
    event_queue.push_back(ev);
  }

  void Window::on_pointer_motion(int32_t x, int32_t y) {
    Event ev;
    ev.type = EventType::MouseMove;
    ev.x = x;
    ev.y = y;
    event_queue.push_back(ev);
  }

  void Window::on_pointer_button(uint32_t button, bool pressed) {
    Event ev;
    ev.type = pressed ? EventType::MouseButtonPress : EventType::MouseButtonRelease;
    ev.button = button;
    event_queue.push_back(ev);
  }

  void Window::on_pointer_axis(double dy) {
    Event ev;
    ev.type = EventType::Scroll;
    ev.dy = dy > 0 ? -1 : 1;
    event_queue.push_back(ev);
  }

  void Window::on_key(uint32_t key, bool pressed) {
    Event ev;
    ev.type = pressed ? EventType::KeyDown : EventType::KeyUp;
    if (xkb_state_ptr)
      ev.key = xkb_state_key_get_one_sym(static_cast<struct xkb_state*>(xkb_state_ptr), key + 8);
    else
      ev.key = key;
    event_queue.push_back(ev);
  }

  void Window::on_modifiers(uint32_t depressed, uint32_t latched,
                          uint32_t locked, uint32_t group) {
    if (xkb_state_ptr)
      xkb_state_update_mask(static_cast<struct xkb_state*>(xkb_state_ptr),
        depressed, latched, locked, 0, 0, group);
  }

  void Window::on_keymap(int32_t fd, uint32_t size) {
    char* str = static_cast<char*>(mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0));
    if (str != MAP_FAILED) {
      if (!xkb_ctx_ptr) xkb_ctx_ptr = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
      if (xkb_map_ptr) xkb_keymap_unref(static_cast<xkb_keymap*>(xkb_map_ptr));
      xkb_map_ptr = xkb_keymap_new_from_string(static_cast<xkb_context*>(xkb_ctx_ptr), str,
        XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
      if (xkb_state_ptr) xkb_state_unref(static_cast<struct xkb_state*>(xkb_state_ptr));
      xkb_state_ptr = xkb_state_new(static_cast<xkb_keymap*>(xkb_map_ptr));
      munmap(str, size);
    }
    ::close(fd);
  }

  void Window::on_seat_capabilities(uint32_t caps) {
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
      pointer = wl_seat_get_pointer(seat);
      wl_pointer_add_listener(pointer, &detail::pointer_listener, this);
    }
    else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && pointer) {
      wl_pointer_destroy(pointer);
      pointer = nullptr;
    }
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
      keyboard = wl_seat_get_keyboard(seat);
      wl_keyboard_add_listener(keyboard, &detail::keyboard_listener, this);
    }
    else if (!(caps & WL_SEAT_CAPABILITY_KEYBOARD) && keyboard) {
      wl_keyboard_destroy(keyboard);
      keyboard = nullptr;
    }
  }

} // namespace Rinegine::Graphics::Wayland