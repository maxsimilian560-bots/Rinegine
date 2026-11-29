#pragma once
/**
 * @file
 * @brief Платформенный слой: общие типы и контракт имён.
 *
 * Каждая платформа — отдельное пространство имён
 * (Rinegine::Graphics::X11 / ::Wayland / ::Win32) с одинаковым классом
 * Window и семантикой. Окно даёт нативные хэндлы для бэкендов рендера
 * (BackendInitParams::native_display/native_window) и очередь событий.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

namespace Rinegine::Graphics {

  /// Режим окна (имена из старого API Graphics).
  enum class WindowType {
    Windowed,    ///< обычное окно с рамкой
    Fullscreen,  ///< полноэкранное
    Borderless   ///< без рамки, на весь экран
  };

  /// Настройки окна (общие для платформ).
  struct WindowSettings {
    Kernel::vec2<uint32_t> resolution = { 1024, 720 }; ///< размер клиентской области
    Kernel::String name = "Powered by Rinegine";       ///< заголовок
    WindowType type = WindowType::Windowed;            ///< режим
    bool transparent = false;   ///< прозрачный фон (если поддерживается)
    bool center_cursor = false; ///< курсор в центре при создании
    int msaa = 0;               ///< подсказка MSAA для визуала (X11/GLX)
  };

  /// Тип события окна.
  enum class EventType {
    Empty,               ///< пусто (None — макрос X11)
    Resize,              ///< изменение размера (width/height)
    Close,               ///< запрос закрытия (кнопка окна)
    KeyDown,             ///< нажатие клавиши (key = keysym)
    KeyUp,               ///< отпускание клавиши
    MouseMove,           ///< движение мыши (x/y)
    MouseButtonPress,    ///< нажатие кнопки (button, x/y)
    MouseButtonRelease,  ///< отпускание кнопки
    Scroll               ///< колесо (dx/dy)
  };

  /// Событие окна.
  struct Event {
    EventType type = EventType::Empty; ///< тип
    uint32_t key = 0;      ///< keysym (KeyPress/KeyRelease)
    uint32_t button = 0;   ///< номер кнопки (1..5)
    int x = 0, y = 0;      ///< позиция мыши
    int dx = 0, dy = 0;    ///< дельты колёса
    uint32_t width = 0, height = 0; ///< новый размер (Resize)
  };

} // namespace Rinegine::Graphics