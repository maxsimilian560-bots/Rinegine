#pragma once
/**
 * @file
 * @brief OpenGL: системные GL-заголовки и загрузчик функций (без glad).
 *
 * Платформы:
 *  - Desktop-Linux: GLX. GL 1.1 экспортируется libGL (Mesa экспортирует и
 *    функции 2.0+, поэтому вызовы прямые); контекст через glXCreateContext.
 *  - Win32: WGL. opengl32.dll экспортирует только GL 1.1 — функции 2.0+
 *    вызываются через загруженные указатели rg_&lt;имя&gt; (макросы-ремапы
 *    gl* → rg_gl*), загрузчик wglGetProcAddress.
 *  - Android: OpenGL ES 3.0 + EGL. Fixed-function (GL 1.1) отсутствует —
 *    legacy-пути выключаются (RG_OPENGL_ES), профиль всегда 3.3+ (ES3).
 *    Функции ES3 экспортируются libGLESv3 — вызовы прямые; загрузчик
 *    eglGetProcAddress используется для расширений.
 *
 * Функции GL 2.0+ загружаются после создания контекста (MakeCurrent) —
 * указатели rg_&lt;имя&gt;. Контекстные расширения (GLX/WGL/EGL) грузятся
 * в платформенном слое контекста (src/backend/opengl/context_*.hpp).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#if defined(__ANDROID__)
  // Android: OpenGL ES 3.0 + EGL (fixed-function отсутствует).
  #define RG_OPENGL_ES 1
  #include <EGL/egl.h>
  #include <EGL/eglext.h>
  #include <GLES3/gl3.h>
  #include <GLES3/gl3ext.h>
#elif defined(_WIN32)
  // Win32: desktop GL (opengl32) + WGL.
  #ifndef GL_GLEXT_PROTOTYPES
    #define GL_GLEXT_PROTOTYPES 1
  #endif
  #include <windows.h>
  #include <GL/gl.h>
  #include <GL/glext.h>
  #include <GL/wglext.h>
#else
  // Desktop-Linux: GLX. Прототипы GL 2.0+ из glext.h нужны для decltype.
  #ifndef GL_GLEXT_PROTOTYPES
    #define GL_GLEXT_PROTOTYPES 1
  #endif
  #include <GL/gl.h>
  #include <GL/glext.h>
  #include <GL/glx.h>
  #include <GL/glxext.h>
#endif

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Список функций GL 2.0+, загружаемых через платформенный GetProcAddress.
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

    /// Платформенный загрузчик адреса GL-функции (GLX/WGL/EGL).
    inline void* GetGLProcAddress(const char* name) {
#if defined(__ANDROID__)
      return reinterpret_cast<void*>(eglGetProcAddress(name));
#elif defined(_WIN32)
      return reinterpret_cast<void*>(wglGetProcAddress(name));
#else
      return reinterpret_cast<void*>(
        glXGetProcAddressARB(reinterpret_cast<const GLubyte*>(name)));
#endif
    }

#if defined(__ANDROID__)
    /// eglSwapInterval (EGL 1.0+) — vsync; грузится через eglGetProcAddress.
    inline PFNEGLSWAPINTERVALPROC eglSwapIntervalPtr = nullptr;
#elif defined(_WIN32)
    /// wglCreateContextAttribsARB (WGL_ARB_create_context) — контексты 3.3+.
    inline PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = nullptr;
    /// wglSwapIntervalEXT (WGL_EXT_swap_control) — vsync.
    inline PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = nullptr;
    // opengl32.dll экспортирует только GL 1.1: функции 2.0+ вызываем через
    // загруженные указатели. glGetIntegerv (GL 1.0) экспортируется — прямой.
    #define glCreateShader rg_glCreateShader
    #define glShaderSource rg_glShaderSource
    #define glCompileShader rg_glCompileShader
    #define glGetShaderiv rg_glGetShaderiv
    #define glGetShaderInfoLog rg_glGetShaderInfoLog
    #define glCreateProgram rg_glCreateProgram
    #define glAttachShader rg_glAttachShader
    #define glLinkProgram rg_glLinkProgram
    #define glGetProgramiv rg_glGetProgramiv
    #define glGetProgramInfoLog rg_glGetProgramInfoLog
    #define glUseProgram rg_glUseProgram
    #define glDeleteShader rg_glDeleteShader
    #define glDeleteProgram rg_glDeleteProgram
    #define glGetUniformLocation rg_glGetUniformLocation
    #define glGetAttribLocation rg_glGetAttribLocation
    #define glUniform1i rg_glUniform1i
    #define glUniform1f rg_glUniform1f
    #define glUniform4f rg_glUniform4f
    #define glUniformMatrix4fv rg_glUniformMatrix4fv
    #define glEnableVertexAttribArray rg_glEnableVertexAttribArray
    #define glDisableVertexAttribArray rg_glDisableVertexAttribArray
    #define glVertexAttribPointer rg_glVertexAttribPointer
    #define glGenBuffers rg_glGenBuffers
    #define glBindBuffer rg_glBindBuffer
    #define glBufferData rg_glBufferData
    #define glDeleteBuffers rg_glDeleteBuffers
    #define glGenVertexArrays rg_glGenVertexArrays
    #define glBindVertexArray rg_glBindVertexArray
    #define glDeleteVertexArrays rg_glDeleteVertexArrays
    #define glActiveTexture rg_glActiveTexture
    #define glBindAttribLocation rg_glBindAttribLocation
    #define glGetStringi rg_glGetStringi
#else
    /// glXCreateContextAttribsARB (GLX_ARB_create_context) — контексты 3.3+.
    inline PFNGLXCREATECONTEXTATTRIBSARBPROC glXCreateContextAttribsARB = nullptr;
    /// glXSwapIntervalEXT (GLX_EXT_swap_control) — vsync.
    inline PFNGLXSWAPINTERVALEXTPROC glXSwapIntervalEXT = nullptr;
    /// glXSwapIntervalSGI (GLX_SGI_swap_control) — vsync fallback.
    inline PFNGLXSWAPINTERVALSGIPROC glXSwapIntervalSGI = nullptr;
#endif

    /// Платформенный контекст GL (нативные хэндлы).
#if defined(__ANDROID__)
    struct GLContext {
      EGLDisplay display = EGL_NO_DISPLAY; ///< EGL-дисплей
      EGLConfig config = nullptr;          ///< выбранный конфиг
      EGLSurface surface = EGL_NO_SURFACE; ///< оконная поверхность
      EGLContext context = EGL_NO_CONTEXT; ///< контекст ES3
    };
#elif defined(_WIN32)
    struct GLContext {
      HWND window = nullptr;   ///< окно (HWND)
      HDC dc = nullptr;        ///< контекст устройства
      HGLRC context = nullptr; ///< GL-контекст (WGL)
    };
#else
    struct GLContext {
      Display* display = nullptr; ///< X11 display
      Window window = 0;          ///< X11 window
      GLXContext context = nullptr; ///< GLX-контекст
    };
#endif

  } // namespace detail
} // namespace Rinegine::Graphics::OpenGL