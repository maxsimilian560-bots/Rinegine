#pragma once
/**
 * @file
 * @brief OpenGL: платформенный контекст WGL (Win32).
 *
 * Пиксель-формат выбирается ChoosePixelFormat/SetPixelFormat (double-buffer,
 * RGBA8, depth 24, stencil 8). Контекст 3.3+/4.6 core создаётся через
 * wglCreateContextAttribsARB (WGL_ARB_create_context); для загрузки расширения
 * сначала создаётся временный контекст (wglGetProcAddress требует текущего
 * контекста). Fallback — compat-контекст wglCreateContext (профиль 2.0).
 *
 * MSAA на WGL — best-effort: базовый ChoosePixelFormat не запрашивает сэмплы
 * (WGL_ARB_pixel_format требует отдельного dummy-контекста до выбора формата).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Создать WGL-контекст и сделать текущим.
    bool CreateContext(const BackendInitParams& params, GLContext& out,
                       uint32_t& version, bool& core) {
      HWND hwnd = static_cast<HWND>(params.native_window);
      if (!hwnd) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: native_window (HWND) is required (Win32/WGL)").c_str());
        return false;
      }
      HDC dc = GetDC(hwnd);
      if (!dc) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: GetDC failed").c_str());
        return false;
      }

      PIXELFORMATDESCRIPTOR pfd{};
      pfd.nSize = sizeof(pfd);
      pfd.nVersion = 1;
      pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
      pfd.iPixelType = PFD_TYPE_RGBA;
      pfd.cColorBits = 32;
      pfd.cDepthBits = 24;
      pfd.cStencilBits = 8;
      pfd.iLayerType = PFD_MAIN_PLANE;
      const int pf = ChoosePixelFormat(dc, &pfd);
      if (pf == 0 || !SetPixelFormat(dc, pf, &pfd)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: ChoosePixelFormat/SetPixelFormat failed").c_str());
        ReleaseDC(hwnd, dc);
        return false;
      }

      // Временный контекст — чтобы wglGetProcAddress отдал расширения.
      HGLRC temp = wglCreateContext(dc);
      if (!temp || !wglMakeCurrent(dc, temp)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: wglCreateContext (temp) failed").c_str());
        if (temp) wglDeleteContext(temp);
        ReleaseDC(hwnd, dc);
        return false;
      }
      wglCreateContextAttribsARB =
        reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(
          GetGLProcAddress("wglCreateContextAttribsARB"));
      wglSwapIntervalEXT =
        reinterpret_cast<PFNWGLSWAPINTERVALEXTPROC>(GetGLProcAddress("wglSwapIntervalEXT"));

      HGLRC ctx = nullptr;
      version = 0;
      core = false;
      const uint32_t try_versions[3] = { 460, 330, 200 };
      for (int i = 0; i < 3; ++i) {
        const uint32_t want = params.gl_version != 0 ? params.gl_version : try_versions[i];
        if (params.gl_version != 0 && i > 0) break;
        if (want >= 330 && wglCreateContextAttribsARB) {
          const int major = static_cast<int>(want / 100);
          const int minor = static_cast<int>((want % 100) / 10);
          const int attribs[] = {
            WGL_CONTEXT_MAJOR_VERSION_ARB, major,
            WGL_CONTEXT_MINOR_VERSION_ARB, minor,
            WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            0
          };
          ctx = wglCreateContextAttribsARB(dc, nullptr, attribs);
          if (ctx) { version = want; core = true; break; }
        }
        else if (want == 200) {
          ctx = temp; // compat-контекст (fixed-function + шейдеры)
          temp = nullptr;
          version = 200;
          core = false;
          break;
        }
        if (params.gl_version != 0) break;
      }
      if (!ctx) {
        // core не создан — оставляем compat-контекст.
        ctx = temp;
        temp = nullptr;
        version = 200;
        core = false;
      }
      if (!ctx) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: failed to create WGL context").c_str());
        if (temp) wglDeleteContext(temp);
        ReleaseDC(hwnd, dc);
        return false;
      }
      if (temp) {
        wglMakeCurrent(dc, nullptr);
        wglDeleteContext(temp);
      }
      if (!wglMakeCurrent(dc, ctx)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: wglMakeCurrent failed").c_str());
        wglDeleteContext(ctx);
        ReleaseDC(hwnd, dc);
        return false;
      }
      out.window = hwnd;
      out.dc = dc;
      out.context = ctx;
      return true;
    }

    /// Освободить WGL-контекст.
    void DestroyContext(GLContext& ctx) {
      if (ctx.dc) wglMakeCurrent(ctx.dc, nullptr);
      if (ctx.context) wglDeleteContext(ctx.context);
      if (ctx.dc && ctx.window) ReleaseDC(ctx.window, ctx.dc);
      ctx = GLContext{};
    }

    /// Обмен буферов (SwapBuffers GDI).
    void SwapBuffers(GLContext& ctx) {
      if (ctx.dc) ::SwapBuffers(ctx.dc);
    }

    /// VSync через WGL_EXT_swap_control.
    void SetVSyncPlatform(GLContext& ctx, bool on) {
      (void)ctx;
      if (wglSwapIntervalEXT) wglSwapIntervalEXT(on ? 1 : 0);
    }

  } // namespace detail
} // namespace Rinegine::Graphics::OpenGL