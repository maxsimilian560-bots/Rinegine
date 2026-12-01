#pragma once
/**
 * @file
 * @brief OpenGL: шейдеры — компиляция/линковка, перекомпиляция на лету,
 * uniform'ы, встроенные исходники (идеи и имена из старых shgl120/330/460).
 *
 * Атрибуты фиксированы (порядок старого Shader::ATTRIB_CONST):
 *   location 0 = inVertex (vec3), 1 = inColor (vec4), 2 = inTexCoord (vec2).
 * Uniform'ы встроенных шейдеров: projMat, viewMat, modelMat (mat4),
 * tex_2d (sampler2D), setTexture (int), ColorSet (int).
 *
 * Математика исправлена относительно старых shgl*:
 *   gl_Position = projMat * viewMat * modelMat * vec4(inVertex, 1)
 * (column-major, стандартная конвенция; в старом 330 был row-vector обход).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Скомпилировать один шейдер; 0 при ошибке (лог пишется в Debug).
    static GLuint CompileStage(GLenum type, const char* src, const char* label) {
      GLuint sh = glCreateShader(type);
      glShaderSource(sh, 1, &src, nullptr);
      glCompileShader(sh);
      GLint ok = 0;
      glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
      if (!ok) {
        char log[2048];
        GLsizei len = 0;
        glGetShaderInfoLog(sh, sizeof(log), &len, log);
        RG_LOGPOST_ERROR(Kernel::String(Kernel::String("OpenGL shader compile failed (") + label + "): " + log).c_str());
        glDeleteShader(sh);
        return 0;
      }
      return sh;
    }

    /// Слинковать программу из двух стадий; 0 при ошибке.
    static GLuint LinkProgram(GLuint vs, GLuint fs) {
      GLuint prog = glCreateProgram();
      glAttachShader(prog, vs);
      glAttachShader(prog, fs);
      glBindAttribLocation(prog, 0, "inVertex");
      glBindAttribLocation(prog, 1, "inColor");
      glBindAttribLocation(prog, 2, "inTexCoord");
      glLinkProgram(prog);
      GLint ok = 0;
      glGetProgramiv(prog, GL_LINK_STATUS, &ok);
      if (!ok) {
        char log[2048];
        GLsizei len = 0;
        glGetProgramInfoLog(prog, sizeof(log), &len, log);
        RG_LOGPOST_ERROR(Kernel::String(Kernel::String("OpenGL program link failed: ") + log).c_str());
        glDeleteProgram(prog);
        return 0;
      }
      return prog;
    }

    /// Кэш локаций uniform'ов матриц.
    static void CacheMatrixLocations(ShaderRecord& rec) {
      rec.loc_proj = glGetUniformLocation(rec.prog, "projMat");
      rec.loc_view = glGetUniformLocation(rec.prog, "viewMat");
      rec.loc_model = glGetUniformLocation(rec.prog, "modelMat");
    }

    static ShaderRecord& ShaderByHandle(ShaderHandle h) {
      static ShaderRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.shaders.size()) return invalid;
      return s.shaders[h - 1];
    }

  } // namespace detail

  ShaderSource DefaultShaderSource(uint32_t version) {
    ShaderSource out;
#ifdef RG_OPENGL_ES
    // OpenGL ES 3.0: #version 300 es + precision (fixed-function отсутствует).
    (void)version;
    out.vertex =
      "#version 300 es\n"
      "precision highp float;\n"
      "uniform mat4 projMat;\n"
      "uniform mat4 viewMat;\n"
      "uniform mat4 modelMat;\n"
      "in vec3 inVertex;\n"
      "in vec4 inColor;\n"
      "in vec2 inTexCoord;\n"
      "out vec4 color;\n"
      "out vec2 texCoord;\n"
      "void main() {\n"
      "  color = inColor;\n"
      "  texCoord = inTexCoord;\n"
      "  gl_Position = projMat * viewMat * modelMat * vec4(inVertex, 1.0);\n"
      "}\n";
    out.fragment =
      "#version 300 es\n"
      "precision highp float;\n"
      "uniform sampler2D tex_2d;\n"
      "uniform int setTexture;\n"
      "uniform int ColorSet;\n"
      "in vec4 color;\n"
      "in vec2 texCoord;\n"
      "out vec4 Frag;\n"
      "void main() {\n"
      "  Frag = color;\n"
      "  if (setTexture > 0) {\n"
      "    Frag *= texture(tex_2d, texCoord);\n"
      "    if (ColorSet == 1) Frag.rgb = color.rgb;\n"
      "  }\n"
      "}\n";
    return out;
#else
    if (version < 330) {
      out.vertex =
        "#version 120\n"
        "uniform mat4 projMat, viewMat, modelMat;\n"
        "attribute vec3 inVertex;\n"
        "attribute vec4 inColor;\n"
        "attribute vec2 inTexCoord;\n"
        "varying vec4 color;\n"
        "varying vec2 texCoord;\n"
        "void main() {\n"
        "  color = inColor;\n"
        "  texCoord = inTexCoord;\n"
        "  gl_Position = projMat * viewMat * modelMat * vec4(inVertex, 1.0);\n"
        "}\n";
      out.fragment =
        "#version 120\n"
        "uniform sampler2D tex_2d;\n"
        "uniform int setTexture;\n"
        "uniform int ColorSet;\n"
        "varying vec4 color;\n"
        "varying vec2 texCoord;\n"
        "void main() {\n"
        "  vec4 Frag = color;\n"
        "  if (setTexture > 0) {\n"
        "    Frag *= texture2D(tex_2d, texCoord);\n"
        "    if (ColorSet == 1) Frag.rgb = color.rgb;\n"
        "  }\n"
        "  gl_FragColor = Frag;\n"
        "}\n";
    }
    else {
      const char* ver = version >= 460 ? "#version 460 core\n" : "#version 330 core\n";
      out.vertex = Kernel::String(ver) +
        "uniform mat4 projMat;\n"
        "uniform mat4 viewMat;\n"
        "uniform mat4 modelMat;\n"
        "in vec3 inVertex;\n"
        "in vec4 inColor;\n"
        "in vec2 inTexCoord;\n"
        "out vec4 color;\n"
        "out vec2 texCoord;\n"
        "void main() {\n"
        "  color = inColor;\n"
        "  texCoord = inTexCoord;\n"
        "  gl_Position = projMat * viewMat * modelMat * vec4(inVertex, 1.0);\n"
        "}\n";
      out.fragment = Kernel::String(ver) +
        "uniform sampler2D tex_2d;\n"
        "uniform int setTexture;\n"
        "uniform int ColorSet;\n"
        "in vec4 color;\n"
        "in vec2 texCoord;\n"
        "out vec4 Frag;\n"
        "void main() {\n"
        "  Frag = color;\n"
        "  if (setTexture > 0) {\n"
        "    Frag *= texture(tex_2d, texCoord);\n"
        "    if (ColorSet == 1) Frag.rgb = color.rgb;\n"
        "  }\n"
        "}\n";
    }
#endif
    return out;
  }

  ShaderHandle CreateShader(const ShaderSource& src) {
    using namespace detail;
    State& s = GetState();
    if (!glCreateShader) return 0;
    const GLuint vs = CompileStage(GL_VERTEX_SHADER, src.vertex.c_str(), "vertex");
    if (!vs) return 0;
    const GLuint fs = CompileStage(GL_FRAGMENT_SHADER, src.fragment.c_str(), "fragment");
    if (!fs) { glDeleteShader(vs); return 0; }
    const GLuint prog = LinkProgram(vs, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);
    if (!prog) return 0;
    ShaderRecord rec;
    rec.prog = prog;
    CacheMatrixLocations(rec);
    s.shaders.push_back(rec);
    return static_cast<ShaderHandle>(s.shaders.size());
  }

  bool RecompileShader(ShaderHandle sh, const ShaderSource& src) {
    using namespace detail;
    State& s = GetState();
    ShaderRecord& rec = ShaderByHandle(sh);
    if (!rec.prog) return false;
    const GLuint vs = CompileStage(GL_VERTEX_SHADER, src.vertex.c_str(), "vertex");
    if (!vs) return false;
    const GLuint fs = CompileStage(GL_FRAGMENT_SHADER, src.fragment.c_str(), "fragment");
    if (!fs) { glDeleteShader(vs); return false; }
    const GLuint prog = LinkProgram(vs, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);
    if (!prog) return false;
    glDeleteProgram(rec.prog);
    rec.prog = prog;
    CacheMatrixLocations(rec);
    if (s.current_shader == sh || s.default_shader == sh)
      glUseProgram(prog);
    return true;
  }

  void UseShader(ShaderHandle sh) {
    using namespace detail;
    State& s = GetState();
    ShaderHandle target = sh != 0 ? sh : s.default_shader;
    ShaderRecord& rec = ShaderByHandle(target);
    if (!rec.prog) return;
    glUseProgram(rec.prog);
    s.current_shader = target;
  }

  void DestroyShader(ShaderHandle sh) {
    using namespace detail;
    State& s = GetState();
    ShaderRecord& rec = ShaderByHandle(sh);
    if (!rec.prog) return;
    if (s.current_shader == sh) {
      glUseProgram(0);
      s.current_shader = 0;
    }
    glDeleteProgram(rec.prog);
    rec.prog = 0;
  }

  namespace detail {
    /// UniformLocation по имени для хэндла (0 = активная программа).
    /// Программа активируется: uniform'ы пишутся только в текущую программу.
    static GLint UniformLocation(ShaderHandle sh, const char* name) {
      State& s = GetState();
      ShaderHandle target = sh != 0 ? sh : ActiveShader();
      ShaderRecord& rec = ShaderByHandle(target);
      if (!rec.prog) return -1;
      glUseProgram(rec.prog);
      return glGetUniformLocation(rec.prog, name);
    }
  }

  void SetUniformMat4(ShaderHandle sh, const char* name, const mat4& m) {
    using namespace detail;
    const GLint loc = detail::UniformLocation(sh, name);
    if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, m.ptr());
  }
  void SetUniformVec4(ShaderHandle sh, const char* name, Kernel::vec4<float> v) {
    using namespace detail;
    const GLint loc = detail::UniformLocation(sh, name);
    if (loc >= 0) glUniform4f(loc, v.x, v.y, v.z, v.w);
  }
  void SetUniformFloat(ShaderHandle sh, const char* name, float v) {
    using namespace detail;
    const GLint loc = detail::UniformLocation(sh, name);
    if (loc >= 0) glUniform1f(loc, v);
  }
  void SetUniformInt(ShaderHandle sh, const char* name, int v) {
    using namespace detail;
    const GLint loc = detail::UniformLocation(sh, name);
    if (loc >= 0) glUniform1i(loc, v);
  }

} // namespace Rinegine::Graphics::OpenGL