#pragma once
/**
 * @file
 * @brief OpenGL: платформенный контекст GLX (Desktop-Linux).
 *
 * CreateContext/DestroyContext/SwapBuffers/SetVSyncPlatform — платформенный
 * интерфейс, используемый нейтральным Init (context.hpp). ChooseVisual
 * отдаёт XVisualInfo платформе X11 (окно создаётся с этим визуалом).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Выбрать FBConfig с заданным MSAA (или без) и вернуть его визуал.
    static GLXFBConfig ChooseFBConfig(Display* d, int screen, int msaa, XVisualInfo** out_vi) {
      const int base[] = {
        GLX_X_RENDERABLE, True,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_DOUBLEBUFFER, True,
        GLX_DEPTH_SIZE, 24,
        GLX_STENCIL_SIZE, 8,
        None
      };
      int count = 0;
      GLXFBConfig* configs = glXChooseFBConfig(d, screen, base, &count);
      if (!configs || count == 0) return nullptr;

      GLXFBConfig best = nullptr;
      int best_samples = -1;
      for (int i = 0; i < count; ++i) {
        int samples = 0, sample_buffers = 0;
        glXGetFBConfigAttrib(d, configs[i], GLX_SAMPLES, &samples);
        glXGetFBConfigAttrib(d, configs[i], GLX_SAMPLE_BUFFERS, &sample_buffers);
        if (msaa > 0) {
          if (sample_buffers && samples >= msaa && samples > best_samples) {
            best = configs[i];
            best_samples = samples;
          }
        }
        else if (best == nullptr) {
          best = configs[i];
        }
      }
      if (!best && msaa > 0) best = configs[0]; // MSAA недоступен — берём первый
      if (best && out_vi) *out_vi = glXGetVisualFromFBConfig(d, best);
      XFree(configs);
      return best;
    }

    /// Создать GLX-контекст и сделать текущим (2.0 compat / 3.3 core / 4.6 core).
    bool CreateContext(const BackendInitParams& params, GLContext& out,
                       uint32_t& version, bool& core) {
      Display* d = static_cast<Display*>(params.native_display);
      if (!d || params.native_window == nullptr) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: native_display/native_window are required (X11/GLX)").c_str());
        return false;
      }
      const int screen = DefaultScreen(d);
      XVisualInfo* vi = nullptr;
      GLXFBConfig fb = ChooseFBConfig(d, screen, params.msaa, &vi);
      if (!fb || !vi) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: no suitable GLX FBConfig/visual").c_str());
        return false;
      }

      glXCreateContextAttribsARB =
        reinterpret_cast<PFNGLXCREATECONTEXTATTRIBSARBPROC>(
          GetGLProcAddress("glXCreateContextAttribsARB"));

      GLXContext ctx = nullptr;
      version = 0;
      core = false;
      const uint32_t try_versions[3] = { 460, 330, 200 };
      for (int i = 0; i < 3; ++i) {
        const uint32_t want = params.gl_version != 0 ? params.gl_version : try_versions[i];
        if (params.gl_version != 0 && i > 0) break; // явная версия — без fallback
        if (want >= 330 && glXCreateContextAttribsARB) {
          const int major = static_cast<int>(want / 100);
          const int minor = static_cast<int>((want % 100) / 10);
          const int attribs[] = {
            GLX_CONTEXT_MAJOR_VERSION_ARB, major,
            GLX_CONTEXT_MINOR_VERSION_ARB, minor,
            GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
            None
          };
          ctx = glXCreateContextAttribsARB(d, fb, nullptr, True, attribs);
          if (ctx) { version = want; core = true; break; }
        }
        else if (want == 200) {
          ctx = glXCreateContext(d, vi, nullptr, True);
          if (ctx) { version = 200; core = false; break; }
        }
        if (params.gl_version != 0) break;
      }
      XFree(vi);
      if (!ctx) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: failed to create GLX context").c_str());
        return false;
      }
      const Window win = static_cast<Window>(reinterpret_cast<uintptr_t>(params.native_window));
      if (!glXMakeCurrent(d, win, ctx)) {
        RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: glXMakeCurrent failed").c_str());
        glXDestroyContext(d, ctx);
        return false;
      }
      out.display = d;
      out.window = win;
      out.context = ctx;
      return true;
    }

    /// Освободить GLX-контекст.
    void DestroyContext(GLContext& ctx) {
      if (ctx.display) glXMakeCurrent(ctx.display, None, nullptr);
      if (ctx.context && ctx.display) glXDestroyContext(ctx.display, ctx.context);
      ctx = GLContext{};
    }

    /// Обмен буферов (glXSwapBuffers).
    void SwapBuffers(GLContext& ctx) {
      if (ctx.display) glXSwapBuffers(ctx.display, ctx.window);
    }

    /// VSync через GLX_EXT_swap_control / GLX_SGI_swap_control.
    void SetVSyncPlatform(GLContext& ctx, bool on) {
      if (!ctx.display) return;
      glXSwapIntervalEXT =
        reinterpret_cast<PFNGLXSWAPINTERVALEXTPROC>(GetGLProcAddress("glXSwapIntervalEXT"));
      glXSwapIntervalSGI =
        reinterpret_cast<PFNGLXSWAPINTERVALSGIPROC>(GetGLProcAddress("glXSwapIntervalSGI"));
      const int interval = on ? 1 : 0;
      if (glXSwapIntervalEXT)
        glXSwapIntervalEXT(ctx.display, ctx.window, interval);
      else if (glXSwapIntervalSGI)
        glXSwapIntervalSGI(interval);
    }

  } // namespace detail

  XVisualInfo* ChooseVisual(void* native_display, int msaa) {
    Display* d = static_cast<Display*>(native_display);
    if (!d) return nullptr;
    XVisualInfo* vi = nullptr;
    detail::ChooseFBConfig(d, DefaultScreen(d), msaa, &vi);
    return vi;
  }

} // namespace Rinegine::Graphics::OpenGL