#pragma once
/**
 * @file
 * @brief Vulkan: состояние — очистка, viewport, vsync, матричные слоты.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    static mat4& CurrentSlot(State& s) {
      switch (s.matrix_mode) {
        case MatrixMode::Model: return s.model;
        case MatrixMode::View: return s.view;
        default: return s.projection;
      }
    }

  } // namespace detail

  void Clear(uint32_t bits, Kernel::vec4<float> color) {
    using namespace detail;
    State& s = GetState();
    s.clear_color = color;
    s.clear_depth = (bits & static_cast<uint32_t>(ClearBits::Depth)) != 0;
    if (!s.frame_open) return; // применится в начале следующего кадра
    VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
    VkClearAttachment att[2];
    uint32_t count = 0;
    if (bits & static_cast<uint32_t>(ClearBits::Color)) {
      att[count].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      att[count].colorAttachment = 0;
      att[count].clearValue.color = { { color.x, color.y, color.z, color.w } };
      ++count;
    }
    if (bits & static_cast<uint32_t>(ClearBits::Depth)) {
      att[count].aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
      att[count].clearValue.depthStencil = { 1.0f, 0 };
      ++count;
    }
    if (count == 0) return;
    VkClearRect rect{};
    rect.rect.extent = s.extent;
    rect.layerCount = 1;
    vkCmdClearAttachments(cmd, count, att, 1, &rect);
  }

  void SetViewport(int x, int y, uint32_t width, uint32_t height) {
    detail::State& s = detail::GetState();
    s.vp_x = x;
    s.vp_y = y;
    s.vp_w = width;
    s.vp_h = height;
    if (!s.frame_open) return;
    VkViewport vp{};
    vp.x = static_cast<float>(x);
    vp.y = static_cast<float>(y);
    vp.width = static_cast<float>(width);
    vp.height = static_cast<float>(height);
    vp.maxDepth = 1.0f;
    vkCmdSetViewport(s.cmd_buffers[s.current_image], 0, 1, &vp);
  }

  void SetVSync(bool on) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || s.vsync == on) return;
    vkDeviceWaitIdle(s.device);
    DestroySwapchainObjects();
    if (s.swapchain) vkDestroySwapchainKHR(s.device, s.swapchain, nullptr);
    s.swapchain = VK_NULL_HANDLE;
    s.vsync = on;
    s.frame_open = false;
    if (!CreateSwapchain() || !CreateFramebuffers() || !CreateCommandBuffers())
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::SetVSync: swapchain recreation failed").c_str());
  }

  void SetMatrixMode(MatrixMode mode) { detail::GetState().matrix_mode = mode; }

  void LoadIdentity() { detail::CurrentSlot(detail::GetState()) = mat4(); }

  void LoadMatrixf(const mat4& m) { detail::CurrentSlot(detail::GetState()) = m; }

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
  }
  void Rotatef(float angle_deg, float x, float y, float z) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = rotate(detail::CurrentSlot(s), radians(angle_deg),
      Kernel::vec3<float>(x, y, z));
  }
  void Scalef(float x, float y, float z) {
    detail::State& s = detail::GetState();
    detail::CurrentSlot(s) = scale(detail::CurrentSlot(s), Kernel::vec3<float>(x, y, z));
  }
  void Ortho(float left, float right, float bottom, float top, float znear, float zfar) {
    detail::CurrentSlot(detail::GetState()) = ortho(left, right, bottom, top, znear, zfar);
  }
  void Frustum(float left, float right, float bottom, float top, float znear, float zfar) {
    detail::CurrentSlot(detail::GetState()) = frustum(left, right, bottom, top, znear, zfar);
  }
  void Perspective(float fovy_deg, float aspect, float znear, float zfar) {
    detail::CurrentSlot(detail::GetState()) = perspective(radians(fovy_deg), aspect, znear, zfar);
  }

} // namespace Rinegine::Graphics::Vulkan