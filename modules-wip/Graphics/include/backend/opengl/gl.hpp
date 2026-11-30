#pragma once
/**
 * @file
 * @brief OpenGL: системные GL-заголовки и загрузчик функций (без glad).
 *
 * GL 1.1 вызываются напрямую (экспортируются libGL/opengl32). Функции
 * GL 2.0+ загружаются через glXGetProcAddressARB (Linux) после создания
 * контекста — указатели rg_&lt;имя&gt;. Расширения GLX (создание контекста
 * 3.3+/4.6, vsync) грузятся там же.
 *
 * Зависимости: mesa (Linux, пакет mesa: GL/gl.h, GL/glext.h, GL/glx.h,
 * GL/glxext.h) — см. документацию модуля.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#if defined(_WIN32) || defined(__ANDROID__)
  // Win32-путь (WGL) и Android-путь (EGL) подключаются на этапах платформ
  // win32/android; до тех пор бэкенд OpenGL на этих ОС — заглушка
  // (src/backend/opengl/stub.hpp). Desktop-Linux использует GLX.
  #define RG_OPENGL_UNAVAILABLE 1
#else
  // Прототипы GL 2.0+ из glext.h нужны для decltype в загрузчике.
  #ifndef GL_GLEXT_PROTOTYPES
    #define GL_GLEXT_PROTOTYPES 1
  #endif
  #include <GL/gl.h>
  #include <GL/glext.h>
  #include <GL/glx.h>
  #include <GL/glxext.h>
#endif

#ifndef RG_OPENGL_UNAVAILABLE
namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Список функций GL 2.0+, загружаемых через glXGetProcAddressARB.
    #define RG_GL_FUNCS(X) \
      X(glCreateShader) X(glShaderSource) X(glCompileShader) X(glGetShaderiv) \
      X(glGetShaderInfoLog) X(glCreateProgram) X(glAttachShader) X(glLinkProgram) \
      X(glGetProgramiv) X(glGetProgramInfoLog) X(glUseProgram) X(glDeleteShader) \
      X(glDeleteProgram) X(glGetUniformLocation) X(glGetAttribLocation) \
      X(glUniform1i) X(glUniform1f) X(glUniform4f) X(glUniformMatrix4fv) \
      X(glEnableVertexAttribArray) X(glDisableVertexAttribArray) \
      X(glVertexAttribPointer) X(glGenBuffers) X(glBindBuffer) X(glBufferData) \
      X(glDeleteBuffers) X(glGenVertexArrays) X(glBindVertexArray) \
      X(glDeleteVertexArrays) X(glActiveTexture) X(glBindAttribLocation) \
      X(glGetStringi) X(glGetIntegerv)

    #define RG_GL_DECL(name) inline decltype(&name) rg_##name = nullptr;
    RG_GL_FUNCS(RG_GL_DECL)
    #undef RG_GL_DECL

    /// Загрузить все функции GL 2.0+ (вызывается после MakeCurrent).
    void LoadGLFunctions();

    /// glXCreateContextAttribsARB (GLX_ARB_create_context) — контексты 3.3+.
    inline PFNGLXCREATECONTEXTATTRIBSARBPROC glXCreateContextAttribsARB = nullptr;
    /// glXSwapIntervalEXT (GLX_EXT_swap_control) — vsync.
    inline PFNGLXSWAPINTERVALEXTPROC glXSwapIntervalEXT = nullptr;
    /// glXSwapIntervalSGI (GLX_SGI_swap_control) — vsync fallback.
    inline PFNGLXSWAPINTERVALSGIPROC glXSwapIntervalSGI = nullptr;

  } // namespace detail
} // namespace Rinegine::Graphics::OpenGL
#endif // RG_OPENGL_UNAVAILABLE
