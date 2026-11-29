#pragma once
/**
 * @file
 * @brief OpenGL: GPU-буферы (вершинные/индексные).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {
  namespace detail {

    static GLenum ToGLTarget(BufferTarget t) {
      return t == BufferTarget::Index ? GL_ELEMENT_ARRAY_BUFFER : GL_ARRAY_BUFFER;
    }

    static BufferRecord& BufferByHandle(BufferHandle h) {
      static BufferRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.buffers.size()) return invalid;
      return s.buffers[h - 1];
    }

  } // namespace detail

  BufferHandle CreateBuffer(BufferTarget target) {
    using namespace detail;
    State& s = GetState();
    if (!rg_glGenBuffers) return 0;
    GLuint id = 0;
    rg_glGenBuffers(1, &id);
    if (!id) return 0;
    BufferRecord rec;
    rec.id = id;
    rec.target = target;
    s.buffers.push_back(rec);
    return static_cast<BufferHandle>(s.buffers.size());
  }

  void BufferData(BufferHandle buf, const void* data, size_t bytes) {
    using namespace detail;
    detail::BufferRecord& rec = detail::BufferByHandle(buf);
    if (!rec.id) return;
    const GLenum t = detail::ToGLTarget(rec.target);
    rg_glBindBuffer(t, rec.id);
    rg_glBufferData(t, static_cast<GLsizeiptr>(bytes), data, GL_DYNAMIC_DRAW);
    rec.bytes = bytes;
  }

  void BindBuffer(BufferHandle buf) {
    using namespace detail;
    detail::BufferRecord& rec = detail::BufferByHandle(buf);
    if (!rec.id) return;
    rg_glBindBuffer(detail::ToGLTarget(rec.target), rec.id);
  }

  void DestroyBuffer(BufferHandle buf) {
    using namespace detail;
    detail::BufferRecord& rec = detail::BufferByHandle(buf);
    if (!rec.id) return;
    rg_glDeleteBuffers(1, &rec.id);
    rec.id = 0;
    rec.bytes = 0;
  }

} // namespace Rinegine::Graphics::OpenGL