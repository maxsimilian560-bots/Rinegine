#pragma once
/**
 * @file
 * @brief OpenGL: нейтральный Init/Shutdown/Present/SetVSync.
 *
 * Платформенный контекст (GLX/WGL/EGL) создаётся в context_*.hpp через
 * detail::CreateContext/DestroyContext/SwapBuffers/SetVSyncPlatform. Общая
 * часть Init (загрузчик функций, сведения о драйвере, встроенный шейдер,
 * scratch VAO/VBO, состояние GL) платформенно-независима.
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

  } // namespace detail

  bool Init(const BackendInitParams& params) {
    using namespace detail;
    State& s = GetState();
    if (s.init) return true;

    uint32_t version = 0;
    bool core = false;
    if (!CreateContext(params, s.ctx, version, core)) return false;

    LoadGLFunctions();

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
      DestroyContext(s.ctx);
      return false;
    }
    s.current_shader = s.default_shader;
    if (version >= 330) UseShader(s.default_shader);

    if (version >= 330) {
      glGenVertexArrays(1, &s.scratch_vao);
      glBindVertexArray(s.scratch_vao);
      glGenBuffers(1, &s.scratch_vbo);
      glGenBuffers(1, &s.scratch_ebo);
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
#ifndef RG_OPENGL_ES
    // В ES мультисэмплинг задаётся EGL-конфигом, glEnable(GL_MULTISAMPLE) нет.
    if (params.msaa > 0) glEnable(GL_MULTISAMPLE);
#endif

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
    if (s.version >= 330) {
      glDeleteBuffers(1, &s.scratch_ebo);
      glDeleteBuffers(1, &s.scratch_vbo);
      glDeleteVertexArrays(1, &s.scratch_vao);
    }
    for (size_t i = 0; i < s.shaders.size(); ++i)
      if (s.shaders[i].prog) glDeleteProgram(s.shaders[i].prog);
    for (size_t i = 0; i < s.buffers.size(); ++i)
      if (s.buffers[i].id) glDeleteBuffers(1, &s.buffers[i].id);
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
    DestroyContext(s.ctx);
    s = State{};
  }

  bool IsInit() { return detail::GetState().init; }

  BackendInfo GetInfo() { return detail::GetState().info; }

  void Present() {
    detail::State& s = detail::GetState();
    if (s.init) detail::SwapBuffers(s.ctx);
  }

  void SetVSync(bool on) {
    using namespace detail;
    State& s = GetState();
    s.vsync = on;
    if (!s.init) return;
    SetVSyncPlatform(s.ctx, on);
  }

} // namespace Rinegine::Graphics::OpenGL