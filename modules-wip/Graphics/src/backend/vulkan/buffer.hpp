#pragma once
/**
 * @file
 * @brief Vulkan: GPU-буферы (вершинные/индексные, host-visible).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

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
    if (!s.device) return 0;
    BufferRecord rec;
    rec.target = target;
    const VkBufferUsageFlags usage = target == BufferTarget::Index
      ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (!CreateHostBuffer(65536, usage, rec.buf, rec.mem, rec.mapped)) return 0;
    rec.bytes = 65536;
    s.buffers.push_back(rec);
    return static_cast<BufferHandle>(s.buffers.size());
  }

  void BufferData(BufferHandle buf, const void* data, size_t bytes) {
    using namespace detail;
    State& s = GetState();
    BufferRecord& rec = BufferByHandle(buf);
    if (!rec.buf || !data || bytes == 0) return;
    if (bytes > rec.bytes) {
      // Рост: пересоздать буфер большего размера.
      DestroyHostBuffer(rec.buf, rec.mem, rec.mapped);
      size_t cap = rec.bytes ? rec.bytes : 65536;
      while (cap < bytes) cap *= 2;
      const VkBufferUsageFlags usage = rec.target == BufferTarget::Index
        ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
      if (!CreateHostBuffer(cap, usage, rec.buf, rec.mem, rec.mapped)) {
        rec.bytes = 0;
        return;
      }
      rec.bytes = cap;
    }
    __builtin_memcpy(rec.mapped, data, bytes);
  }

  void BindBuffer(BufferHandle buf) {
    using namespace detail;
    State& s = GetState();
    BufferRecord& rec = BufferByHandle(buf);
    if (!rec.buf) return;
    EnsureFrame();
    if (!s.frame_open) return;
    VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
    if (rec.target == BufferTarget::Index) {
      vkCmdBindIndexBuffer(cmd, rec.buf, 0, VK_INDEX_TYPE_UINT32);
    }
    else {
      VkDeviceSize offset = 0;
      vkCmdBindVertexBuffers(cmd, 0, 1, &rec.buf, &offset);
    }
  }

  void DestroyBuffer(BufferHandle buf) {
    detail::BufferRecord& rec = detail::BufferByHandle(buf);
    if (!rec.buf) return;
    detail::DestroyHostBuffer(rec.buf, rec.mem, rec.mapped);
    rec.bytes = 0;
  }

  void SetVertexAttributes(BufferHandle buf) {
    // Vertex layout фиксирован в пайплайне (location 0/1/2 = pos/color/uv).
    BindBuffer(buf);
  }

} // namespace Rinegine::Graphics::Vulkan