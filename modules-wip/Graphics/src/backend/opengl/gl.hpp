#pragma once
/**
 * @file
 * @brief OpenGL: реализация загрузчика функций GL 2.0+.
 *
 * Адреса берутся через платформенный GetGLProcAddress (GLX/WGL/EGL).
 * Контекстные расширения (glXCreateContextAttribsARB / wglCreateContextAttribsARB /
 * eglSwapInterval) грузятся в платформенном слое контекста.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    void LoadGLFunctions() {
      // decltype(rg_##name) — тип указателя на функцию (не зависит от ремапов).
      #define RG_GL_LOAD(name) \
        rg_##name = reinterpret_cast<decltype(rg_##name)>(GetGLProcAddress(#name));
      RG_GL_FUNCS(RG_GL_LOAD)
      #undef RG_GL_LOAD
    }

  } // namespace detail
} // namespace Rinegine::Graphics::OpenGL