#pragma once
/**
 * @file
 * @brief Vulkan: отрисовка — DrawPolygons/DrawMesh (этап 1), буферный API —
 * следующий этап.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {

  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !vertices || count == 0) return;
    EnsureFrame();
    if (!s.frame_open) return;
    ShaderRecord& rec = ShaderByHandle(ActiveShader());
    const int topo = static_cast<int>(mode);
    if (!rec.pipelines[topo])
      rec.pipelines[topo] = CreatePipeline(rec, ToTopology(mode));
    if (!rec.pipelines[topo]) return;
    VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, rec.pipelines[topo]);
    UploadMatrices();
    UploadVertices(vertices, count);
    vkCmdDraw(cmd, static_cast<uint32_t>(count), 1, 0, 0);
  }

  void DrawMesh(const Mesh& mesh) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || mesh.vertices.empty()) return;
    if (mesh.indices.empty()) {
      DrawPolygons(DrawMode::Triangles, mesh.vertices.data(), mesh.vertices.size());
      return;
    }
    // Этап 1: разворачивание индексов на CPU (индексный буфер — этап буферов).
    Kernel::Array<Vertex> expanded;
    expanded.resize(mesh.indices.size());
    for (size_t i = 0; i < mesh.indices.size(); ++i)
      expanded[i] = mesh.vertices[mesh.indices[i]];
    DrawPolygons(DrawMode::Triangles, expanded.data(), expanded.size());
  }

  void DrawArrays(DrawMode, size_t, size_t) {
    RG_LOGPOST_ERROR(Kernel::String("Vulkan::DrawArrays: buffer API is the next stage; use DrawPolygons/DrawMesh").c_str());
  }
  void DrawElements(DrawMode, size_t) {
    RG_LOGPOST_ERROR(Kernel::String("Vulkan::DrawElements: buffer API is the next stage; use DrawMesh").c_str());
  }

} // namespace Rinegine::Graphics::Vulkan