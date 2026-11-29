#pragma once
/**
 * @file
 * @brief OpenGL: контекст GLX (2.0 compat / 3.3 core / 4.6 core), Init/Shutdown,
 * Present, vsync, сведения о драйвере.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    State& GetState() {
      static State state;
      return state;
    }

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

  } // namespace detail

  XVisualInfo* ChooseVisual(void* native_display, int msaa) {
    Display* d = static_cast<Display*>(native_display);
    if (!d) return nullptr;
    XVisualInfo* vi = nullptr;
    detail::ChooseFBConfig(d, DefaultScreen(d), msaa, &vi);
    return vi;
  }

  bool Init(const BackendInitParams& params) {
    using namespace detail;
    State& s = GetState();
    if (s.init) return true;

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

    // Загрузить расширения GLX до создания контекста.
    rg_glXCreateContextAttribsARB =
      reinterpret_cast<PFNGLXCREATECONTEXTATTRIBSARBPROC>(
        glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXCreateContextAttribsARB")));

    GLXContext ctx = nullptr;
    uint32_t version = 0;
    bool core = false;

    const uint32_t try_versions[3] = { 460, 330, 200 };
    for (int i = 0; i < 3; ++i) {
      const uint32_t want = params.gl_version != 0 ? params.gl_version : try_versions[i];
      if (params.gl_version != 0 && i > 0) break; // явная версия — без fallback
      if (want >= 330 && rg_glXCreateContextAttribsARB) {
        const int major = static_cast<int>(want / 100);
        const int minor = static_cast<int>((want % 100) / 10);
        const int attribs[] = {
          GLX_CONTEXT_MAJOR_VERSION_ARB, major,
          GLX_CONTEXT_MINOR_VERSION_ARB, minor,
          GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
          None
        };
        ctx = rg_glXCreateContextAttribsARB(d, fb, nullptr, True, attribs);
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
    if (!glXMakeCurrent(d, static_cast<Window>(reinterpret_cast<uintptr_t>(params.native_window)), ctx)) {
      RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: glXMakeCurrent failed").c_str());
      glXDestroyContext(d, ctx);
      return false;
    }

    LoadGLFunctions();

    s.display = d;
    s.window = static_cast<Window>(reinterpret_cast<uintptr_t>(params.native_window));
    s.context = ctx;
    s.version = version;
    s.core = core;
    s.width = params.width;
    s.height = params.height;
    s.vsync = params.vsync;

    const GLubyte* ver = glGetString(GL_VERSION);
    const GLubyte* vendor = glGetString(GL_VENDOR);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    s.info.name = "OpenGL";
    s.info.version = ver ? reinterpret_cast<const char*>(ver) : "";
    s.info.vendor = vendor ? reinterpret_cast<const char*>(vendor) : "";
    s.info.renderer = renderer ? reinterpret_cast<const char*>(renderer) : "";
    s.info.api_version = version;

    // Встроенный шейдер по профилю (см. src/backend/opengl/shader.hpp).
    s.default_shader = CreateShader(DefaultShaderSource(version));
    if (s.default_shader == 0) {
      RG_LOGPOST_ERROR(Kernel::String("OpenGL::Init: default shader compilation failed").c_str());
      glXDestroyContext(d, ctx);
      return false;
    }
    s.current_shader = s.default_shader;
    if (version >= 330) UseShader(s.default_shader);

    if (version >= 330) {
      rg_glGenVertexArrays(1, &s.scratch_vao);
      rg_glBindVertexArray(s.scratch_vao);
      rg_glGenBuffers(1, &s.scratch_vbo);
      rg_glGenBuffers(1, &s.scratch_ebo);
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (params.msaa > 0) glEnable(GL_MULTISAMPLE);

    glViewport(0, 0, static_cast<GLsizei>(params.width), static_cast<GLsizei>(params.height));
    SetVSync(params.vsync);

    s.init = true;
    RG_LOGPOST_INFO(Kernel::String("OpenGL backend init: " + s.info.version + " (" + s.info.renderer + ")").c_str());
    return true;
  }

  void Shutdown() {
    using namespace detail;
    State& s = GetState();
    if (!s.init) return;
    glXMakeCurrent(s.display, None, nullptr);
    if (s.version >= 330) {
      rg_glDeleteBuffers(1, &s.scratch_ebo);
      rg_glDeleteBuffers(1, &s.scratch_vbo);
      rg_glDeleteVertexArrays(1, &s.scratch_vao);
    }
    for (size_t i = 0; i < s.shaders.size(); ++i)
      if (s.shaders[i].prog) rg_glDeleteProgram(s.shaders[i].prog);
    for (size_t i = 0; i < s.buffers.size(); ++i)
      if (s.buffers[i].id) rg_glDeleteBuffers(1, &s.buffers[i].id);
    for (size_t i = 0; i < s.fonts.size(); ++i) {
      if (s.fonts[i].face) FT_Done_Face(s.fonts[i].face);
      if (s.fonts[i].atlas) {
        const GLuint id = s.textures[s.fonts[i].atlas - 1].id;
        if (id) glDeleteTextures(1, &id);
      }
    }
    if (s.ft) FT_Done_FreeType(s.ft);
    for (size_t i = 0; i < s.textures.size(); ++i)
      if (s.textures[i].id) glDeleteTextures(1, &s.textures[i].id);
    s.shaders.clear();
    s.buffers.clear();
    s.fonts.clear();
    s.textures.clear();
    glXDestroyContext(s.display, s.context);
    s = State{};
  }

  bool IsInit() { return detail::GetState().init; }

  BackendInfo GetInfo() { return detail::GetState().info; }

  void Present() {
    detail::State& s = detail::GetState();
    if (s.init) glXSwapBuffers(s.display, s.window);
  }

  void SetVSync(bool on) {
    using namespace detail;
    State& s = GetState();
    s.vsync = on;
    if (!s.init) return;
    const int interval = on ? 1 : 0;
    if (rg_glXSwapIntervalEXT)
      rg_glXSwapIntervalEXT(s.display, s.window, interval);
    else if (rg_glXSwapIntervalSGI)
      rg_glXSwapIntervalSGI(interval);
  }

} // namespace Rinegine::Graphics::OpenGL