#pragma once
/**
 * @file
 * @brief OpenGL: платформенный контекст EGL (Android, OpenGL ES 3.0).
 *
 * eglGetDisplay(EGL_DEFAULT_DISPLAY) → eglInitialize → eglChooseConfig
 * (EGL_OPENGL_ES3_BIT, RGBA8, depth 24, stencil 8) → eglCreateWindowSurface
 * (ANativeWindow*) → eglBindAPI(EGL_OPENGL_ES_API) → eglCreateContext
 * (EGL_CONTEXT_CLIENT_VERSION=3) → eglMakeCurrent. Профиль всегда ES3
 * (version=330, core=true): fixed-function в ES отсутствует.
 *
 * native_window = ANativeWindow* (Android::Window::native_window());
 * native_display не используется (EGL_DEFAULT_DISPLAY).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Создать EGL-контекст ES3 и сделать текущим.
    bool CreateContext(const BackendInitParams& params, GLContext& out,
                       uint32_t& version, bool& core) {
      if (params.native_window == nullptr) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: native_window (ANativeWindow*) is required (Android/EGL)").c_str());
        return false;
      }
      EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
      if (display == EGL_NO_DISPLAY) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglGetDisplay failed").c_str());
        return false;
      }
      EGLint major = 0, minor = 0;
      if (!eglInitialize(display, &major, &minor)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglInitialize failed").c_str());
        return false;
      }

      const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE
      };
      EGLConfig config = nullptr;
      EGLint num_configs = 0;
      if (!eglChooseConfig(display, config_attribs, &config, 1, &num_configs) || num_configs == 0) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglChooseConfig failed").c_str());
        eglTerminate(display);
        return false;
      }

      EGLNativeWindowType native = static_cast<EGLNativeWindowType>(params.native_window);
      EGLSurface surface = eglCreateWindowSurface(display, config, native, nullptr);
      if (surface == EGL_NO_SURFACE) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglCreateWindowSurface failed").c_str());
        eglTerminate(display);
        return false;
      }

      if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglBindAPI(EGL_OPENGL_ES_API) failed").c_str());
        eglDestroySurface(display, surface);
        eglTerminate(display);
        return false;
      }
      const EGLint context_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
      };
      EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attribs);
      if (context == EGL_NO_CONTEXT) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglCreateContext failed").c_str());
        eglDestroySurface(display, surface);
        eglTerminate(display);
        return false;
      }
      if (!eglMakeCurrent(display, surface, surface, context)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: eglMakeCurrent failed").c_str());
        eglDestroyContext(display, context);
        eglDestroySurface(display, surface);
        eglTerminate(display);
        return false;
      }

      eglSwapIntervalPtr =
        reinterpret_cast<PFNEGLSWAPINTERVALPROC>(GetGLProcAddress("eglSwapInterval"));

      out.display = display;
      out.config = config;
      out.surface = surface;
      out.context = context;
      version = 330; // ES3 — шейдерный профиль (fixed-function отсутствует)
      core = true;
      return true;
    }

    /// Освободить EGL-контекст/поверхность.
    void DestroyContext(GLContext& ctx) {
      if (ctx.display != EGL_NO_DISPLAY) {
        eglMakeCurrent(ctx.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (ctx.context != EGL_NO_CONTEXT) eglDestroyContext(ctx.display, ctx.context);
        if (ctx.surface != EGL_NO_SURFACE) eglDestroySurface(ctx.display, ctx.surface);
        eglTerminate(ctx.display);
      }
      ctx = GLContext{};
    }

    /// Обмен буферов (eglSwapBuffers).
    void SwapBuffers(GLContext& ctx) {
      if (ctx.display != EGL_NO_DISPLAY) eglSwapBuffers(ctx.display, ctx.surface);
    }

    /// VSync через eglSwapInterval.
    void SetVSyncPlatform(GLContext& ctx, bool on) {
      if (ctx.display == EGL_NO_DISPLAY) return;
      if (eglSwapIntervalPtr) eglSwapIntervalPtr(ctx.display, on ? 1 : 0);
      else eglSwapInterval(ctx.display, on ? 1 : 0);
    }

  } // namespace detail
} // namespace Rinegine::Graphics::OpenGL