#pragma once
/**
 * @file
 * @brief Платформа Android: окно ANativeWindow + ввод AInputQueue.
 *
 * Только __ANDROID__ (NDK). Окно и очередь ввода приходят из системы
 * через native_app_glue (android_app::window / ::inputQueue) — приложение
 * передаёт их в init/set_input_queue. Размер и fullscreen задаёт система
 * (resize/set_fullscreen — no-op, документировано).
 *
 * Нативный хэндл: ANativeWindow* — для EGL (eglCreateWindowSurface) и
 * Vulkan VK_KHR_android_surface (интеграция бэкендов — следующий этап).
 *
 * Compile-тест: NDK clang++ --target=aarch64-linux-android21 (см. README
 * тестов). Runtime-проверка требует устройства/эмулятора.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#if defined(__ANDROID__)

#include <android/native_window.h>
#include <android/input.h>
#include <android/looper.h>

namespace Rinegine::Graphics::Android {

  /// Лог-пост платформы (LogPost).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Окно Android.
  class Window {
    ANativeWindow* native = nullptr;   ///< системное окно (не владеем)
    AInputQueue* input = nullptr;      ///< очередь ввода (не владеем)
    bool init_done = false;            ///< окно подключено
    bool close_requested = false;      ///< запрос закрытия
    uint32_t width = 0, height = 0;    ///< текущий размер
    Kernel::Array<Event> event_queue;  ///< очередь событий

  public:
    Window() = default;
    /// Подключить системное окно: visual_info = ANativeWindow*
    /// (android_app::window из native_app_glue).
    bool init(const WindowSettings& settings, void* visual_info) {
      if (init_done) return true;
      native = static_cast<ANativeWindow*>(visual_info);
      if (!native) {
        RG_LOGPOST_ERROR(Kernel::String("Android::Window: ANativeWindow is null").c_str());
        return false;
      }
      ANativeWindow_acquire(native);
      width = static_cast<uint32_t>(ANativeWindow_getWidth(native));
      height = static_cast<uint32_t>(ANativeWindow_getHeight(native));
      (void)settings; // размер задаёт система
      init_done = true;
      return true;
    }

    /// Очередь ввода из android_app::inputQueue.
    void set_input_queue(AInputQueue* queue) { input = queue; }

    /// Отключить окно (система владеет им).
    void close() {
      if (native) { ANativeWindow_release(native); native = nullptr; }
      input = nullptr;
      init_done = false;
      close_requested = false;
      event_queue.clear();
    }
    ~Window() { close(); }

    /// Окно подключено.
    bool is_init() const { return init_done; }
    /// Запрос закрытия (выставляется приложением через on_destroy).
    bool should_close() const { return close_requested; }
    /// Пометить запрос закрытия ( glue APP_CMD_DESTROY ).
    void request_close() { close_requested = true; }

    /// Обработать события ввода (неблокирующий цикл AInputQueue).
    void poll_events() {
      if (!init_done || !input) return;
      AInputEvent* ev = nullptr;
      while (AInputQueue_getEvent(input, &ev) >= 0) {
        if (AInputQueue_preDispatchEvent(input, ev)) continue;
        const int32_t type = AInputEvent_getType(ev);
        Event out;
        if (type == AINPUT_EVENT_TYPE_KEY) {
          const int32_t action = AKeyEvent_getAction(ev);
          out.type = action == AKEY_EVENT_ACTION_DOWN ? EventType::KeyDown : EventType::KeyUp;
          out.key = static_cast<uint32_t>(AKeyEvent_getKeyCode(ev));
          event_queue.push_back(out);
        }
        else if (type == AINPUT_EVENT_TYPE_MOTION) {
          const int32_t action = AMotionEvent_getAction(ev) & AMOTION_EVENT_ACTION_MASK;
          if (action == AMOTION_EVENT_ACTION_MOVE) {
            out.type = EventType::MouseMove;
            out.x = static_cast<int>(AMotionEvent_getX(ev, 0));
            out.y = static_cast<int>(AMotionEvent_getY(ev, 0));
            event_queue.push_back(out);
          }
          else if (action == AMOTION_EVENT_ACTION_DOWN || action == AMOTION_EVENT_ACTION_UP) {
            out.type = action == AMOTION_EVENT_ACTION_DOWN
              ? EventType::MouseButtonPress : EventType::MouseButtonRelease;
            out.button = 1;
            out.x = static_cast<int>(AMotionEvent_getX(ev, 0));
            out.y = static_cast<int>(AMotionEvent_getY(ev, 0));
            event_queue.push_back(out);
          }
        }
        AInputQueue_finishEvent(input, ev, 1);
      }
      // Размер мог измениться (поворот экрана).
      const uint32_t w = static_cast<uint32_t>(ANativeWindow_getWidth(native));
      const uint32_t h = static_cast<uint32_t>(ANativeWindow_getHeight(native));
      if (w != width || h != height) {
        width = w;
        height = h;
        Event out;
        out.type = EventType::Resize;
        out.width = w;
        out.height = h;
        event_queue.push_back(out);
      }
    }

    /// Очередь событий.
    Kernel::Array<Event>& events() { return event_queue; }
    /// EGLDisplay не создаётся платформой — nullptr (бэкенд делает EGL).
    void* native_display() { return nullptr; }
    /// ANativeWindow* для EGL/Vulkan.
    void* native_window() { return native; }
    /// Текущий размер.
    Kernel::vec2<uint32_t> size() const { return { width, height }; }

    /// No-op: заголовок задаёт система.
    void set_title(const Kernel::String&) {}
    /// No-op: размер задаёт система.
    void resize(uint32_t, uint32_t) {}
    /// No-op: fullscreen задаёт система.
    void set_fullscreen(bool) {}
    /// No-op: видимость задаёт система.
    void show() {}
    void hide() {}
  };

} // namespace Rinegine::Graphics::Android

#endif // __ANDROID__