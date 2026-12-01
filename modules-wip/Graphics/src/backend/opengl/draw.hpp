#pragma once
/**
 * @file
 * @brief OpenGL: отрисовка — DrawPolygons/DrawMesh/DrawArrays/DrawElements,
 * клиентские массивы (legacy 2.0, имена из старого func.hpp).
 *
 * Профиль 2.0: fixed-function (glBegin/glEnd, матрицы из слотов).
 * Профили 3.3+/4.6: scratch VAO/VBO, стандартный Vertex-layout, uniform'ы
 * матриц загружаются перед каждым draw.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    void SetupVertexAttributes() {
      // scratch VBO уже привязан и содержит Vertex[]
      glEnableVertexAttribArray(0);
      glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<const void*>(static_cast<uintptr_t>(0)));
      glEnableVertexAttribArray(1);
      glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<const void*>(static_cast<uintptr_t>(12)));
      glEnableVertexAttribArray(2);
      glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<const void*>(static_cast<uintptr_t>(28)));
    }

    /// Отрисовка клиентского массива через fixed-function (2.0).
    /// В OpenGL ES fixed-function отсутствует — no-op (профиль всегда 3.3+).
    static void DrawClientFixed(DrawMode mode, const Vertex* vertices, size_t count) {
#ifndef RG_OPENGL_ES
      // Fixed-function требует отсутствие активной shader-программы.
      if (glUseProgram) glUseProgram(0);
      SyncFixedFunctionMatrices();
      glBegin(ToGLMode(mode));
      for (size_t i = 0; i < count; ++i) {
        const Vertex& v = vertices[i];
        glColor4f(v.color.x, v.color.y, v.color.z, v.color.w);
        glTexCoord2f(v.texcoord.x, v.texcoord.y);
        glVertex3f(v.position.x, v.position.y, v.position.z);
      }
      glEnd();
#else
      (void)mode; (void)vertices; (void)count;
#endif
    }

  } // namespace detail

  void SetVertexAttributes(BufferHandle buf) {
    using namespace detail;
    State& s = GetState();
    if (s.version < 330 || !buf) return;
    BufferRecord& rec = BufferByHandle(buf);
    if (!rec.id || rec.target != BufferTarget::Vertex) return;
    glBindVertexArray(s.scratch_vao);
    glBindBuffer(GL_ARRAY_BUFFER, rec.id);
    SetupVertexAttributes();
  }

  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !vertices || count == 0) return;
    if (s.version < 330) {
      DrawClientFixed(mode, vertices, count);
      return;
    }
    UploadMatrices();
    glBindVertexArray(s.scratch_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s.scratch_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(count * sizeof(Vertex)),
      vertices, GL_DYNAMIC_DRAW);
    SetupVertexAttributes();
    glDrawArrays(ToGLMode(mode), 0, static_cast<GLsizei>(count));
    glBindVertexArray(0);
  }

  void DrawMesh(const Mesh& mesh) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || mesh.vertices.empty()) return;
    const Vertex* verts = mesh.vertices.data();
    const size_t count = mesh.vertices.size();
    if (s.version < 330) {
      if (mesh.indices.empty()) {
        DrawClientFixed(DrawMode::Triangles, verts, count);
      }
      else {
#ifndef RG_OPENGL_ES
        if (glUseProgram) glUseProgram(0); // fixed-function путь
        SyncFixedFunctionMatrices();
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < mesh.indices.size(); ++i) {
          const Vertex& v = verts[mesh.indices[i]];
          glColor4f(v.color.x, v.color.y, v.color.z, v.color.w);
          glTexCoord2f(v.texcoord.x, v.texcoord.y);
          glVertex3f(v.position.x, v.position.y, v.position.z);
        }
        glEnd();
#endif
      }
      return;
    }
    UploadMatrices();
    glBindVertexArray(s.scratch_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s.scratch_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(count * sizeof(Vertex)),
      verts, GL_DYNAMIC_DRAW);
    SetupVertexAttributes();
    if (mesh.indices.empty()) {
      glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count));
    }
    else {
      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s.scratch_ebo);
      glBufferData(GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(uint32_t)),
        mesh.indices.data(), GL_DYNAMIC_DRAW);
      glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()),
        GL_UNSIGNED_INT, nullptr);
    }
    glBindVertexArray(0);
  }

  void DrawArrays(DrawMode mode, size_t first, size_t count) {
    using namespace detail;
    detail::State& s = detail::GetState();
    if (!s.init) return;
    if (s.version >= 330) {
      detail::UploadMatrices();
      glDrawArrays(detail::ToGLMode(mode), static_cast<GLint>(first),
        static_cast<GLsizei>(count));
    }
    else {
      glDrawArrays(detail::ToGLMode(mode), static_cast<GLint>(first),
        static_cast<GLsizei>(count));
    }
  }

  void DrawElements(DrawMode mode, size_t count) {
    using namespace detail;
    detail::State& s = detail::GetState();
    if (!s.init) return;
    if (s.version >= 330) {
      detail::UploadMatrices();
      glDrawElements(detail::ToGLMode(mode), static_cast<GLsizei>(count),
        GL_UNSIGNED_INT, nullptr);
    }
    else {
      glDrawElements(detail::ToGLMode(mode), static_cast<GLsizei>(count),
        GL_UNSIGNED_INT, nullptr);
    }
  }

  // --- legacy: клиентские массивы (профиль 2.0) ---

  // Клиентские массивы (GL 1.1) отсутствуют в OpenGL ES — no-op.
  void VertexPointer(int size, int type, int stride, const void* pointer) {
#ifndef RG_OPENGL_ES
    glVertexPointer(size, type, stride, pointer);
#else
    (void)size; (void)type; (void)stride; (void)pointer;
#endif
  }
  void ColorPointer(int size, int type, int stride, const void* pointer) {
#ifndef RG_OPENGL_ES
    glColorPointer(size, type, stride, pointer);
#else
    (void)size; (void)type; (void)stride; (void)pointer;
#endif
  }
  void TexCoordPointer(int size, int type, int stride, const void* pointer) {
#ifndef RG_OPENGL_ES
    glTexCoordPointer(size, type, stride, pointer);
#else
    (void)size; (void)type; (void)stride; (void)pointer;
#endif
  }
  void EnableClientState(int array) {
#ifndef RG_OPENGL_ES
    switch (array) {
      case 0: glEnableClientState(GL_VERTEX_ARRAY); break;
      case 1: glEnableClientState(GL_COLOR_ARRAY); break;
      case 2: glEnableClientState(GL_TEXTURE_COORD_ARRAY); break;
      default: break;
    }
#else
    (void)array;
#endif
  }
  void DisableClientState(int array) {
#ifndef RG_OPENGL_ES
    switch (array) {
      case 0: glDisableClientState(GL_VERTEX_ARRAY); break;
      case 1: glDisableClientState(GL_COLOR_ARRAY); break;
      case 2: glDisableClientState(GL_TEXTURE_COORD_ARRAY); break;
      default: break;
    }
#else
    (void)array;
#endif
  }

} // namespace Rinegine::Graphics::OpenGL