#pragma once
/**
 * @file
 * @brief OpenGL: реализация загрузчика функций GL 2.0+ и GLX-расширений.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    void LoadGLFunctions() {
      #define RG_GL_LOAD(name) \
        rg_##name = reinterpret_cast<decltype(&name)>( \
          glXGetProcAddressARB(reinterpret_cast<const GLubyte*>(#name)));
      RG_GL_FUNCS(RG_GL_LOAD)
      #undef RG_GL_LOAD

      rg_glXCreateContextAttribsARB =
        reinterpret_cast<PFNGLXCREATECONTEXTATTRIBSARBPROC>(
          glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXCreateContextAttribsARB")));
      rg_glXSwapIntervalEXT =
        reinterpret_cast<PFNGLXSWAPINTERVALEXTPROC>(
          glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalEXT")));
      rg_glXSwapIntervalSGI =
        reinterpret_cast<PFNGLXSWAPINTERVALSGIPROC>(
          glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalSGI")));
    }

  } // namespace detail
} // namespace Rinegine::Graphics::OpenGL