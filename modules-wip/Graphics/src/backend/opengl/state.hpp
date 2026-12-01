#pragma once
/**
 * @file
 * @brief OpenGL: состояние — очистка, viewport, слоты матриц (model/view/
 * projection), синхронизация с fixed-function стеком (2.0) и uniform'ами (3.3+).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    /// Активный слот матрицы по текущему MatrixMode.
    static mat4& CurrentSlot(State& s) {
      switch (s.matrix_mode) {
        case MatrixMode::Model: return s.model;
        case MatrixMode::View: return s.view;
        default: return s.projection;
      }
    }

    ShaderHandle ActiveShader() {
      State& s = GetState();
      return s.current_shader != 0 ? s.current_shader : s.default_shader;
    }

    void SyncFixedFunctionMatrices() {
#ifndef RG_OPENGL_ES
      State& s = GetState();
      if (!s.init || s.version >= 330) return;
      glMatrixMode(GL_PROJECTION);
      glLoadMatrixf(s.projection.ptr());
      glMatrixMode(GL_MODELVIEW);
      const mat4 mv = s.view * s.model;
      glLoadMatrixf(mv.ptr());
#endif
    }

    void UploadMatrices() {
      State& s = GetState();
      ShaderRecord& rec = ShaderByHandle(ActiveShader());
      if (!rec.prog) return;
      // Программа должна быть активна до записи uniform'ов (core profile).
      glUseProgram(rec.prog);
      if (rec.loc_proj >= 0)
        glUniformMatrix4fv(rec.loc_proj, 1, GL_FALSE, s.projection.ptr());
      if (rec.loc_view >= 0)
        glUniformMatrix4fv(rec.loc_view, 1, GL_FALSE, s.view.ptr());
      if (rec.loc_model >= 0)
        glUniformMatrix4fv(rec.loc_model, 1, GL_FALSE, s.model.ptr());
    }

    GLenum ToGLMode(DrawMode mode) {
      switch (mode) {
        case DrawMode::Points: return GL_POINTS;
        case DrawMode::Lines: return GL_LINES;
        case DrawMode::LineStrip: return GL_LINE_STRIP;
        case DrawMode::TriangleStrip: return GL_TRIANGLE_STRIP;
        case DrawMode::TriangleFan: return GL_TRIANGLE_FAN;
        default: return GL_TRIANGLES;
      }
    }

  } // namespace detail

  void Clear(uint32_t bits, Kernel::vec4<float> color) {
    glClearColor(color.x, color.y, color.z, color.w);
    GLbitfield mask = 0;
    if (bits & static_cast<uint32_t>(ClearBits::Color)) mask |= GL_COLOR_BUFFER_BIT;
    if (bits & static_cast<uint32_t>(ClearBits::Depth)) mask |= GL_DEPTH_BUFFER_BIT;
    if (bits & static_cast<uint32_t>(ClearBits::Stencil)) mask |= GL_STENCIL_BUFFER_BIT;
    if (mask) glClear(mask);
  }

  void SetViewport(int x, int y, uint32_t width, uint32_t height) {
    glViewport(x, y, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
  }

  bool ReadPixels(int x, int y, uint32_t width, uint32_t height, BYTE* out_rgba) {
    if (!detail::GetState().init || !out_rgba) return false;
    glReadPixels(x, y, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
      GL_RGBA, GL_UNSIGNED_BYTE, out_rgba);
    return true;
  }

  void SetMatrixMode(MatrixMode mode) { detail::GetState().matrix_mode = mode; }

  void LoadIdentity() {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = mat4();
    detail::SyncFixedFunctionMatrices();
  }

  void LoadMatrixf(const mat4& m) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = m;
    detail::SyncFixedFunctionMatrices();
  }

  mat4 GetMatrix(MatrixMode mode) {
    detail::State& s = detail::GetState();
    switch (mode) {
      case MatrixMode::Model: return s.model;
      case MatrixMode::View: return s.view;
      default: return s.projection;
    }
  }

  void Translatef(float x, float y, float z) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = translate(detail::CurrentSlot(s), Kernel::vec3<float>(x, y, z));
    detail::SyncFixedFunctionMatrices();
  }

  void Rotatef(float angle_deg, float x, float y, float z) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = rotate(detail::CurrentSlot(s), radians(angle_deg),
      Kernel::vec3<float>(x, y, z));
    detail::SyncFixedFunctionMatrices();
  }

  void Scalef(float x, float y, float z) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = scale(detail::CurrentSlot(s), Kernel::vec3<float>(x, y, z));
    detail::SyncFixedFunctionMatrices();
  }

  void Ortho(float left, float right, float bottom, float top, float znear, float zfar) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = ortho(left, right, bottom, top, znear, zfar);
    detail::SyncFixedFunctionMatrices();
  }

  void Frustum(float left, float right, float bottom, float top, float znear, float zfar) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = frustum(left, right, bottom, top, znear, zfar);
    detail::SyncFixedFunctionMatrices();
  }

  void Perspective(float fovy_deg, float aspect, float znear, float zfar) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = perspective(radians(fovy_deg), aspect, znear, zfar);
    detail::SyncFixedFunctionMatrices();
  }

} // namespace Rinegine::Graphics::OpenGL