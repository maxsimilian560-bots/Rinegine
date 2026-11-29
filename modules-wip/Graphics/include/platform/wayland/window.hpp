#pragma once
/**
 * @file
 * @brief Платформа Wayland: окно на wl_surface + xdg-shell (без GLFW).
 *
 * Тот же контракт, что X11::Window. Нативные хэндлы: wl_display* и
 * wl_surface* (для Vulkan VK_KHR_wayland_surface — следующий этап).
 *
 * Особенности Wayland: размер задаёт композитор (resize() — no-op,
 * событие Resize приходит из xdg_toplevel.configure); клавиши —
 * evdev keycode → keysym через xkbcommon.
 *
 * Сгенерированный xdg-shell-client.h: wayland-scanner client-header
 * (wayland-protocols, stable/xdg-shell) — пересоздание см. README тестов.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#include <wayland-client.h>
#include "xdg-shell-client.h"

namespace Rinegine::Graphics::Wayland {

  /// Лог-пост платформы (LogPost).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Окно Wayland.
  class Window {
    wl_display* display = nullptr;      ///< соединение с композитором
    wl_registry* registry = nullptr;    ///< реестр глобалов
    wl_compositor* compositor = nullptr;///< композитор
    wl_surface* surface = nullptr;      ///< поверхность окна
    xdg_wm_base* wm_base = nullptr;     ///< xdg_shell
    xdg_surface* xdg_surf = nullptr;    ///< xdg-поверхность
    xdg_toplevel* toplevel = nullptr;   ///< toplevel-окно
    wl_seat* seat = nullptr;            ///< место ввода
    wl_pointer* pointer = nullptr;      ///< указатель
    wl_keyboard* keyboard = nullptr;    ///< клавиатура
    void* xkb_ctx_ptr = nullptr;            ///< xkb_context*
    void* xkb_map_ptr = nullptr;            ///< xkb_keymap*
    void* xkb_state_ptr = nullptr;          ///< xkb_state_ptr*
    bool init_done = false;             ///< окно создано
    bool close_requested = false;       ///< запрос закрытия
    bool configured = false;            ///< получен первый configure
    uint32_t width = 0, height = 0;     ///< текущий размер
    Kernel::Array<Event> event_queue;   ///< очередь событий
    Kernel::String title;               ///< заголовок

  public:
    Window() = default;
    /// Создать окно (visual_info игнорируется — Wayland не использует
    /// X-визуалы; параметр для совместимости контракта).
    bool init(const WindowSettings& settings, void* visual_info = nullptr);
    /// Уничтожить окно и закрыть соединение.
    void close();
    ~Window();

    /// Окно создано.
    bool is_init() const;
    /// Получен запрос закрытия.
    bool should_close() const;
    /// Обработать входящие события.
    void poll_events();
    /// Очередь событий.
    Kernel::Array<Event>& events();

    /// wl_display* для BackendInitParams.
    void* native_display();
    /// wl_surface* для BackendInitParams.
    void* native_window();
    /// Текущий размер.
    Kernel::vec2<uint32_t> size() const;

    /// Заголовок (xdg_toplevel.set_title).
    void set_title(const Kernel::String& new_title);
    /// No-op: размер задаёт композитор (документировано).
    void resize(uint32_t new_width, uint32_t new_height);
    /// Полноэкранный режим (xdg_toplevel.set_fullscreen).
    void set_fullscreen(bool on);
    /// Показать/скрыть (attach/commit).
    void show();
    void hide();

    // Внутренние обработчики (публичные из-за C-колбэков).
    void on_configure(uint32_t serial, int32_t w, int32_t h);
    void on_close();
    void on_pointer_motion(int32_t x, int32_t y);
    void on_pointer_button(uint32_t button, bool pressed);
    void on_pointer_axis(double dy);
    void on_key(uint32_t key, bool pressed);
    void on_modifiers(uint32_t depressed, uint32_t latched, uint32_t locked, uint32_t group);
    void on_keymap(int32_t fd, uint32_t size);
    void on_seat_capabilities(uint32_t caps);
  };

} // namespace Rinegine::Graphics::Wayland