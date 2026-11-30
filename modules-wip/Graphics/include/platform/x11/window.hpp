#pragma once
/**
 * @file
 * @brief Платформа X11: окно на чистом Xlib (без GLFW).
 *
 * События: Resize (ConfigureNotify), Close (WM_DELETE_WINDOW),
 * KeyPress/KeyRelease (XLookupString → keysym), MouseMove/Button/Scroll.
 * Fullscreen — _NET_WM_STATE_FULLSCREEN, borderless — _MOTIF_WM_HINTS.
 *
 * Для OpenGL-бэкенда окно должно быть создано с визуалом
 * OpenGL::ChooseVisual (передаётся в init третьим параметром); для
 * Vulkan/чистого X11 подходит визуал по умолчанию.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>

namespace Rinegine::Graphics::X11 {

  /// Лог-пост платформы (LogPost).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Окно X11.
  class Window {
    Display* display = nullptr;   ///< соединение с X-сервером
    ::Window handle = 0;          ///< XID окна
    ::Window root = 0;            ///< корневое окно
    Atom wm_delete = 0;           ///< WM_DELETE_WINDOW
    Atom net_wm_state = 0;        ///< _NET_WM_STATE
    Atom net_wm_state_fullscreen = 0; ///< _NET_WM_STATE_FULLSCREEN
    bool init_done = false;       ///< окно создано
    bool close_requested = false; ///< получен запрос закрытия
    bool fullscreen = false;      ///< текущий режим fullscreen
    uint32_t width = 0, height = 0; ///< текущий размер
    Kernel::Array<Event> event_queue; ///< очередь событий
    Kernel::String title;         ///< заголовок

  public:
    Window() = default;
    /// Создать окно. visual_info — XVisualInfo* от OpenGL::ChooseVisual
    /// (nullptr = визуал по умолчанию).
    bool init(const WindowSettings& settings, void* visual_info = nullptr);
    /// Уничтожить окно и закрыть соединение.
    void close();
    ~Window();

    /// Окно создано.
    bool is_init() const;
    /// Получен запрос закрытия.
    bool should_close() const;
    /// Обработать входящие события (заполняет events()).
    void poll_events();
    /// Очередь событий (очищается потребителем).
    Kernel::Array<Event>& events();

    /// Нативный дисплей для BackendInitParams.
    void* native_display();
    /// Нативное окно для BackendInitParams.
    void* native_window();
    /// Текущий размер клиентской области.
    Kernel::vec2<uint32_t> size() const;
    /// Глобальная позиция курсора (XQueryPointer по корневому окну),
    /// в координатах экрана; {0,0} если окно не создано.
    Kernel::vec2<int32_t> cursor_position() const;

    /// Заголовок окна.
    void set_title(const Kernel::String& new_title);
    /// Изменить размер.
    void resize(uint32_t new_width, uint32_t new_height);
    /// Полноэкранный режим (EWMH).
    void set_fullscreen(bool on);
    /// Показать/скрыть окно.
    void show();
    void hide();
  };

} // namespace Rinegine::Graphics::X11