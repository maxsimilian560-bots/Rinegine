#pragma once
/**
 * @file
 * @brief Vulkan: отрисовка — DrawPolygons/DrawMesh/DrawArrays/DrawElements.
 *
 * DrawMesh с индексами использует индексный staging-буфер кадра
 * (vkCmdDrawIndexed); DrawArrays/DrawElements работают с привязанными
 * через BindBuffer/SetVertexAttributes буферами.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    /// Привязать пайплайн активной программы для топологии; false при ошибке.
    static bool BindPipelineFor(DrawMode mode) {
      State& s = GetState();
      ShaderRecord& rec = ShaderByHandle(ActiveShader());
      const int topo = static_cast<int>(mode);
      if (!rec.pipelines[topo])
        rec.pipelines[topo] = CreatePipeline(rec, ToTopology(mode));
      if (!rec.pipelines[topo]) return false;
      vkCmdBindPipeline(s.cmd_buffers[s.current_image],
        VK_PIPELINE_BIND_POINT_GRAPHICS, rec.pipelines[topo]);
      return true;
    }

  } // namespace detail

  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !vertices || count == 0) return;
    EnsureFrame();
    if (!s.frame_open) return;
    if (!BindPipelineFor(mode)) return;
    UploadMatrices();
    UploadVertices(vertices, count);
    vkCmdDraw(s.cmd_buffers[s.current_image], static_cast<uint32_t>(count), 1, 0, 0);
  }

  void DrawMesh(const Mesh& mesh) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || mesh.vertices.empty()) return;
    if (mesh.indices.empty()) {
      DrawPolygons(DrawMode::Triangles, mesh.vertices.data(), mesh.vertices.size());
      return;
    }
    EnsureFrame();
    if (!s.frame_open) return;
    if (!BindPipelineFor(DrawMode::Triangles)) return;
    UploadMatrices();
    UploadVertices(mesh.vertices.data(), mesh.vertices.size());
    UploadIndices(mesh.indices.data(), mesh.indices.size());
    vkCmdDrawIndexed(s.cmd_buffers[s.current_image],
      static_cast<uint32_t>(mesh.indices.size()), 1, 0, 0, 0);
  }

  void DrawArrays(DrawMode mode, size_t first, size_t count) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || count == 0) return;
    EnsureFrame();
    if (!s.frame_open) return;
    if (!BindPipelineFor(mode)) return;
    UploadMatrices();
    vkCmdDraw(s.cmd_buffers[s.current_image], static_cast<uint32_t>(count), 1,
      static_cast<uint32_t>(first), 0);
  }

  void DrawElements(DrawMode mode, size_t count) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || count == 0) return;
    EnsureFrame();
    if (!s.frame_open) return;
    if (!BindPipelineFor(mode)) return;
    UploadMatrices();
    vkCmdDrawIndexed(s.cmd_buffers[s.current_image], static_cast<uint32_t>(count), 1, 0, 0, 0);
  }

} // namespace Rinegine::Graphics::Vulkan