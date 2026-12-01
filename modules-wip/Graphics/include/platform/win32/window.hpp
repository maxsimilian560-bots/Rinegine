#pragma once
/**
 * @file
 * @brief Платформа Win32: окно на чистом Win32 API (без GLFW).
 *
 * События: Resize (WM_SIZE), Close (WM_CLOSE), KeyDown/KeyUp (WM_KEYDOWN,
 * WM_KEYUP; key = virtual-key), MouseMove/Button/Scroll (WM_MOUSEMOVE,
 * WM_LBUTTON/RBUTTON/MBUTTON, WM_MOUSEWHEEL). Fullscreen — WS_POPUP на весь
 * монитор, borderless — WS_POPUP без рамки.
 *
 * Нативные хэндлы для бэкендов: native_display() = HINSTANCE,
 * native_window() = HWND (OpenGL/WGL и Vulkan VK_KHR_win32_surface).
 *
 * Compile-тест: MinGW x86_64-w64-mingw32-g++ (см. tests README).
 * Runtime-проверка требует Windows.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#if defined(_WIN32)

#include <windows.h>

namespace Rinegine::Graphics::Win32 {

  /// Лог-пост платформы (LogPost).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Окно Win32.
  class Window {
    HINSTANCE instance = nullptr;   ///< модуль приложения
    HWND hwnd = nullptr;            ///< окно
    bool init_done = false;         ///< окно создано
    bool close_requested = false;   ///< получен WM_CLOSE
    bool fullscreen = false;        ///< текущий режим fullscreen
    uint32_t width = 0, height = 0; ///< текущий размер клиентской области
    Kernel::Array<Event> event_queue; ///< очередь событий
    Kernel::String title;           ///< заголовок (UTF-8)
    RECT windowed_rect{};           ///< прямоугольник до fullscreen
    DWORD windowed_style = 0;       ///< стиль до fullscreen

    /// UTF-8 → UTF-16 конвертером ядра (буфер wchar_t для Win32 W-функций).
    static Kernel::Array<char16_t> ToWide(const Kernel::String& s) {
      Kernel::Array<char16_t> out;
      out.resize(s.size() + 1);
      const int n = Kernel::Converter::multi_byte_to_wide_char(
        CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()),
        out.data(), static_cast<int>(out.size()));
      if (n <= 0) { out.clear(); out.push_back(0); }
      return out;
    }

    /// Оконная процедура: раскладывает сообщения в очередь событий.
    static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
      Window* self = reinterpret_cast<Window*>(GetWindowLongPtrW(h, GWLP_USERDATA));
      Event e;
      switch (msg) {
        case WM_CLOSE:
          if (self) self->close_requested = true;
          return 0; // не разрушаем окно — потребитель решает по should_close()
        case WM_SIZE:
          if (self) {
            self->width = static_cast<uint32_t>(LOWORD(lp));
            self->height = static_cast<uint32_t>(HIWORD(lp));
            e.type = EventType::Resize;
            e.width = self->width;
            e.height = self->height;
            self->event_queue.push_back(e);
          }
          return 0;
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
          if (self) { e.type = EventType::KeyDown; e.key = static_cast<uint32_t>(wp); self->event_queue.push_back(e); }
          break;
        case WM_KEYUP:
        case WM_SYSKEYUP:
          if (self) { e.type = EventType::KeyUp; e.key = static_cast<uint32_t>(wp); self->event_queue.push_back(e); }
          break;
        case WM_MOUSEMOVE:
          if (self) { e.type = EventType::MouseMove; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_LBUTTONDOWN:
          if (self) { e.type = EventType::MouseButtonPress; e.button = 1; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_LBUTTONUP:
          if (self) { e.type = EventType::MouseButtonRelease; e.button = 1; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_RBUTTONDOWN:
          if (self) { e.type = EventType::MouseButtonPress; e.button = 2; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_RBUTTONUP:
          if (self) { e.type = EventType::MouseButtonRelease; e.button = 2; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_MBUTTONDOWN:
          if (self) { e.type = EventType::MouseButtonPress; e.button = 3; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_MBUTTONUP:
          if (self) { e.type = EventType::MouseButtonRelease; e.button = 3; e.x = static_cast<int>(static_cast<short>(LOWORD(lp))); e.y = static_cast<int>(static_cast<short>(HIWORD(lp))); self->event_queue.push_back(e); }
          return 0;
        case WM_MOUSEWHEEL:
          if (self) { e.type = EventType::Scroll; e.dy = static_cast<int>(GET_WHEEL_DELTA_WPARAM(wp)) / WHEEL_DELTA; self->event_queue.push_back(e); }
          return 0;
        default:
          break;
      }
      return DefWindowProcW(h, msg, wp, lp);
    }

  public:
    Window() = default;
    /// Создать окно. visual_info не используется (WGL выбирает pixel format
    /// сам на HWND); параметр сохранён для единообразия контракта платформ.
    bool init(const WindowSettings& settings, void* visual_info = nullptr) {
      (void)visual_info;
      if (init_done) return true;
      instance = GetModuleHandleW(nullptr);
      title = settings.name;
      width = settings.resolution.x;
      height = settings.resolution.y;

      WNDCLASSEXW wc{};
      wc.cbSize = sizeof(wc);
      wc.lpfnWndProc = &Window::WndProc;
      wc.hInstance = instance;
      wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); // IDC_ARROW
      wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
      wc.lpszClassName = L"RinegineWindow";
      RegisterClassExW(&wc); // повторная регистрация допустима (класс уже есть)

      DWORD style = WS_OVERLAPPEDWINDOW;
      if (settings.type == WindowType::Borderless) style = WS_POPUP;
      else if (settings.type == WindowType::Fullscreen) style = WS_POPUP | WS_VISIBLE;

      Kernel::Array<char16_t> wide = ToWide(title);
      hwnd = CreateWindowExW(0, L"RinegineWindow",
        reinterpret_cast<const wchar_t*>(wide.data()), style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        static_cast<int>(width), static_cast<int>(height),
        nullptr, nullptr, instance, nullptr);
      if (!hwnd) {
        RG_LOGPOST_ERROR(Kernel::String("Win32::Window: CreateWindowExW failed").c_str());
        return false;
      }
      SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

      if (settings.type == WindowType::Fullscreen) {
        fullscreen = true;
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
          SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left,
            mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
        }
      }
      ShowWindow(hwnd, SW_SHOW);
      UpdateWindow(hwnd);
      init_done = true;
      return true;
    }

    /// Уничтожить окно и снять класс.
    void close() {
      if (hwnd) { DestroyWindow(hwnd); hwnd = nullptr; }
      if (instance) UnregisterClassW(L"RinegineWindow", instance);
      init_done = false;
      close_requested = false;
      fullscreen = false;
      event_queue.clear();
    }
    ~Window() { close(); }

    /// Окно создано.
    bool is_init() const { return init_done; }
    /// Получен запрос закрытия (WM_CLOSE).
    bool should_close() const { return close_requested; }

    /// Обработать входящие сообщения (неблокирующий PeekMessage).
    void poll_events() {
      if (!init_done) return;
      MSG msg;
      while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
      }
    }

    /// Очередь событий.
    Kernel::Array<Event>& events() { return event_queue; }

    /// HINSTANCE для BackendInitParams (Vulkan VK_KHR_win32_surface).
    void* native_display() { return instance; }
    /// HWND для BackendInitParams (WGL/Vulkan).
    void* native_window() { return hwnd; }
    /// Текущий размер клиентской области.
    Kernel::vec2<uint32_t> size() const { return { width, height }; }

    /// Заголовок окна.
    void set_title(const Kernel::String& new_title) {
      title = new_title;
      if (hwnd) {
        Kernel::Array<char16_t> wide = ToWide(title);
        SetWindowTextW(hwnd, reinterpret_cast<const wchar_t*>(wide.data()));
      }
    }
    /// Изменить размер клиентской области.
    void resize(uint32_t new_width, uint32_t new_height) {
      if (!hwnd) return;
      RECT rc{ 0, 0, static_cast<LONG>(new_width), static_cast<LONG>(new_height) };
      DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
      AdjustWindowRect(&rc, style, FALSE);
      SetWindowPos(hwnd, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
        SWP_NOMOVE | SWP_NOZORDER);
    }
    /// Полноэкранный режим (WS_POPUP на весь монитор / восстановление).
    void set_fullscreen(bool on) {
      if (!hwnd || on == fullscreen) return;
      if (on) {
        windowed_style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
        GetWindowRect(hwnd, &windowed_rect);
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
        SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
          mi.rcMonitor.right - mi.rcMonitor.left,
          mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
      }
      else {
        SetWindowLongPtrW(hwnd, GWL_STYLE, windowed_style);
        SetWindowPos(hwnd, nullptr, windowed_rect.left, windowed_rect.top,
          windowed_rect.right - windowed_rect.left,
          windowed_rect.bottom - windowed_rect.top, SWP_FRAMECHANGED);
      }
      fullscreen = on;
    }
    /// Показать/скрыть окно.
    void show() { if (hwnd) ShowWindow(hwnd, SW_SHOW); }
    void hide() { if (hwnd) ShowWindow(hwnd, SW_HIDE); }
  };

} // namespace Rinegine::Graphics::Win32

#endif // _WIN32