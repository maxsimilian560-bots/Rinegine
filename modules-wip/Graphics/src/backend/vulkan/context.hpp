#pragma once
/**
 * @file
 * @brief Vulkan: instance/device/surface/swapchain/render pass/синхронизация,
 * Init/Shutdown, управление кадром, Present, ReadPixels.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    /// Выбор формата поверхности (предпочтительно B8G8R8A8_UNORM).
    static VkFormat ChooseSurfaceFormat(VkPhysicalDevice pd, VkSurfaceKHR surface) {
      uint32_t count = 0;
      vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surface, &count, nullptr);
      Kernel::Array<VkSurfaceFormatKHR> formats;
      formats.resize(count);
      vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surface, &count, formats.data());
      for (uint32_t i = 0; i < count; ++i)
        if (formats[i].format == VK_FORMAT_B8G8R8A8_UNORM &&
            formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
          return VK_FORMAT_B8G8R8A8_UNORM;
      return count > 0 ? formats[0].format : VK_FORMAT_B8G8R8A8_UNORM;
    }

    /// Выбор формата глубины.
    static VkFormat ChooseDepthFormat(VkPhysicalDevice pd) {
      const VkFormat candidates[3] = {
        VK_FORMAT_D32_SFLOAT, VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT
      };
      for (int i = 0; i < 3; ++i) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(pd, candidates[i], &props);
        if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
          return candidates[i];
      }
      return VK_FORMAT_D32_SFLOAT;
    }

    /// Views цвета и depth-образы (нужен только device).
    static bool CreateImageViewsAndDepth() {
      State& s = GetState();
      uint32_t count = 0;
      vkGetSwapchainImagesKHR(s.device, s.swapchain, &count, nullptr);
      s.images.resize(count);
      vkGetSwapchainImagesKHR(s.device, s.swapchain, &count, s.images.data());

      s.views.resize(count);
      s.depth_images.resize(count);
      s.depth_memories.resize(count);
      s.depth_views.resize(count);
      s.framebuffers.resize(count);
      s.cmd_buffers.resize(count);
      for (uint32_t i = 0; i < count; ++i) {
        VkImageViewCreateInfo vi{};
        vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vi.image = s.images[i];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = s.format;
        vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        vi.subresourceRange.levelCount = 1;
        vi.subresourceRange.layerCount = 1;
        if (vkCreateImageView(s.device, &vi, nullptr, &s.views[i]) != VK_SUCCESS) return false;

        VkImageCreateInfo di{};
        di.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        di.imageType = VK_IMAGE_TYPE_2D;
        di.format = s.depth_format;
        di.extent = { s.extent.width, s.extent.height, 1 };
        di.mipLevels = 1;
        di.arrayLayers = 1;
        di.samples = VK_SAMPLE_COUNT_1_BIT;
        di.tiling = VK_IMAGE_TILING_OPTIMAL;
        di.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        if (vkCreateImage(s.device, &di, nullptr, &s.depth_images[i]) != VK_SUCCESS) return false;
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(s.device, s.depth_images[i], &req);
        VkMemoryAllocateInfo ai{};
        ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (vkAllocateMemory(s.device, &ai, nullptr, &s.depth_memories[i]) != VK_SUCCESS) return false;
        vkBindImageMemory(s.device, s.depth_images[i], s.depth_memories[i], 0);
        VkImageViewCreateInfo dv{};
        dv.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        dv.image = s.depth_images[i];
        dv.viewType = VK_IMAGE_VIEW_TYPE_2D;
        dv.format = s.depth_format;
        dv.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        dv.subresourceRange.levelCount = 1;
        dv.subresourceRange.layerCount = 1;
        if (vkCreateImageView(s.device, &dv, nullptr, &s.depth_views[i]) != VK_SUCCESS) return false;

      }
      return true;
    }

    /// Framebuffers (нужен render pass).
    static bool CreateFramebuffers() {
      State& s = GetState();
      s.framebuffers.resize(s.images.size());
      for (uint32_t i = 0; i < s.images.size(); ++i) {
        VkImageView attachments[2] = { s.views[i], s.depth_views[i] };
        VkFramebufferCreateInfo fi{};
        fi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fi.renderPass = s.render_pass;
        fi.attachmentCount = 2;
        fi.pAttachments = attachments;
        fi.width = s.extent.width;
        fi.height = s.extent.height;
        fi.layers = 1;
        if (vkCreateFramebuffer(s.device, &fi, nullptr, &s.framebuffers[i]) != VK_SUCCESS) return false;
      }
      return true;
    }

    /// Command buffers (нужен command pool).
    static bool CreateCommandBuffers() {
      State& s = GetState();
      s.cmd_buffers.resize(s.images.size());
      VkCommandBufferAllocateInfo ci{};
      ci.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
      ci.commandPool = s.cmd_pool;
      ci.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
      ci.commandBufferCount = static_cast<uint32_t>(s.cmd_buffers.size());
      return vkAllocateCommandBuffers(s.device, &ci, s.cmd_buffers.data()) == VK_SUCCESS;
    }

    /// Семафоры present (по одному на образ swapchain).
    static bool CreatePresentSemaphores() {
      State& s = GetState();
      s.render_finished.resize(s.images.size());
      for (uint32_t i = 0; i < s.images.size(); ++i) {
        VkSemaphoreCreateInfo si{};
        si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        if (vkCreateSemaphore(s.device, &si, nullptr, &s.render_finished[i]) != VK_SUCCESS) return false;
      }
      return true;
    }

    /// Все объекты swapchain (для пересоздания при SetVSync).
    static bool CreateSwapchainObjects() {
      return CreateImageViewsAndDepth() && CreateFramebuffers() &&
        CreateCommandBuffers() && CreatePresentSemaphores();
    }

    static void DestroySwapchainObjects() {
      State& s = GetState();
      for (size_t i = 0; i < s.render_finished.size(); ++i)
        if (s.render_finished[i]) vkDestroySemaphore(s.device, s.render_finished[i], nullptr);
      s.render_finished.clear();
      if (!s.cmd_buffers.empty())
        vkFreeCommandBuffers(s.device, s.cmd_pool,
          static_cast<uint32_t>(s.cmd_buffers.size()), s.cmd_buffers.data());
      s.cmd_buffers.clear();
      for (size_t i = 0; i < s.framebuffers.size(); ++i)
        if (s.framebuffers[i]) vkDestroyFramebuffer(s.device, s.framebuffers[i], nullptr);
      s.framebuffers.clear();
      for (size_t i = 0; i < s.depth_views.size(); ++i) {
        if (s.depth_views[i]) vkDestroyImageView(s.device, s.depth_views[i], nullptr);
        if (s.depth_images[i]) vkDestroyImage(s.device, s.depth_images[i], nullptr);
        if (s.depth_memories[i]) vkFreeMemory(s.device, s.depth_memories[i], nullptr);
      }
      s.depth_views.clear();
      s.depth_images.clear();
      s.depth_memories.clear();
      for (size_t i = 0; i < s.views.size(); ++i)
        if (s.views[i]) vkDestroyImageView(s.device, s.views[i], nullptr);
      s.views.clear();
      s.images.clear();
    }

    /// Создание swapchain (учитывает s.vsync).
    static bool CreateSwapchain() {
      State& s = GetState();
      VkSurfaceCapabilitiesKHR caps;
      vkGetPhysicalDeviceSurfaceCapabilitiesKHR(s.physical, s.surface, &caps);

      uint32_t pm_count = 0;
      vkGetPhysicalDeviceSurfacePresentModesKHR(s.physical, s.surface, &pm_count, nullptr);
      Kernel::Array<VkPresentModeKHR> modes;
      modes.resize(pm_count);
      vkGetPhysicalDeviceSurfacePresentModesKHR(s.physical, s.surface, &pm_count, modes.data());
      VkPresentModeKHR present_mode = VK_PRESENT_MODE_FIFO_KHR;
      if (!s.vsync) {
        for (uint32_t i = 0; i < pm_count; ++i)
          if (modes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) present_mode = VK_PRESENT_MODE_IMMEDIATE_KHR;
      }

      uint32_t image_count = caps.minImageCount + 1;
      if (caps.maxImageCount > 0 && image_count > caps.maxImageCount)
        image_count = caps.maxImageCount;

      VkExtent2D extent = caps.currentExtent;
      if (extent.width == UINT32_MAX) {
        extent.width = s.width;
        extent.height = s.height;
      }
      s.extent = extent;
      s.format = ChooseSurfaceFormat(s.physical, s.surface);
      s.depth_format = ChooseDepthFormat(s.physical);

      VkSwapchainCreateInfoKHR ci{};
      ci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
      ci.surface = s.surface;
      ci.minImageCount = image_count;
      ci.imageFormat = s.format;
      ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
      ci.imageExtent = extent;
      ci.imageArrayLayers = 1;
      ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
      ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
      ci.preTransform = caps.currentTransform;
      ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
      ci.presentMode = present_mode;
      ci.clipped = VK_TRUE;
      if (vkCreateSwapchainKHR(s.device, &ci, nullptr, &s.swapchain) != VK_SUCCESS) return false;
      return CreateImageViewsAndDepth() && CreatePresentSemaphores();
    }

    void EnsureFrame() {
      State& s = GetState();
      if (!s.init || s.frame_open) return;
      const uint32_t fi = static_cast<uint32_t>(s.frame_count % MaxFramesInFlight);
      vkWaitForFences(s.device, 1, &s.fences[fi], VK_TRUE, UINT64_MAX);
      vkResetFences(s.device, 1, &s.fences[fi]);

      // Граница кадра: сброс bump-указателей и рост staging-буферов по
      // high-water mark прошлого кадра (фенс уже дождался — безопасно).
      s.vertex_offset = 0;
      s.index_offset = 0;
      s.ubo_slot = 0;
      s.current_ubo_offset = 0;
      if (s.vertex_high[fi] > s.vertex_capacity[fi]) {
        size_t cap = s.vertex_capacity[fi] ? s.vertex_capacity[fi] : 65536;
        while (cap < s.vertex_high[fi]) cap *= 2;
        DestroyHostBuffer(s.vertex_buffer[fi], s.vertex_memory[fi], s.vertex_mapped[fi]);
        if (CreateHostBuffer(cap, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
              s.vertex_buffer[fi], s.vertex_memory[fi], s.vertex_mapped[fi]))
          s.vertex_capacity[fi] = cap;
        else
          s.vertex_capacity[fi] = 0;
      }
      s.vertex_high[fi] = 0;
      if (s.index_high[fi] > s.index_capacity[fi]) {
        size_t cap = s.index_capacity[fi] ? s.index_capacity[fi] : 65536;
        while (cap < s.index_high[fi]) cap *= 2;
        DestroyHostBuffer(s.index_buffer[fi], s.index_memory[fi], s.index_mapped[fi]);
        if (CreateHostBuffer(cap, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
              s.index_buffer[fi], s.index_memory[fi], s.index_mapped[fi]))
          s.index_capacity[fi] = cap;
        else
          s.index_capacity[fi] = 0;
      }
      s.index_high[fi] = 0;

      VkResult acq = vkAcquireNextImageKHR(s.device, s.swapchain, UINT64_MAX,
        s.image_available[fi], VK_NULL_HANDLE, &s.current_image);
      if (acq != VK_SUCCESS && acq != VK_SUBOPTIMAL_KHR) return;

      VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
      vkResetCommandBuffer(cmd, 0);
      VkCommandBufferBeginInfo bi{};
      bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
      bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
      vkBeginCommandBuffer(cmd, &bi);

      VkClearValue clears[2];
      clears[0].color = { { s.clear_color.x, s.clear_color.y, s.clear_color.z, s.clear_color.w } };
      clears[1].depthStencil = { 1.0f, 0 };
      VkRenderPassBeginInfo ri{};
      ri.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
      ri.renderPass = s.render_pass;
      ri.framebuffer = s.framebuffers[s.current_image];
      ri.renderArea.extent = s.extent;
      ri.clearValueCount = 2;
      ri.pClearValues = clears;
      vkCmdBeginRenderPass(cmd, &ri, VK_SUBPASS_CONTENTS_INLINE);

      VkViewport vp{};
      vp.x = static_cast<float>(s.vp_x);
      vp.y = static_cast<float>(s.vp_y);
      vp.width = static_cast<float>(s.vp_w ? s.vp_w : s.extent.width);
      vp.height = static_cast<float>(s.vp_h ? s.vp_h : s.extent.height);
      vp.maxDepth = 1.0f;
      vkCmdSetViewport(cmd, 0, 1, &vp);
      VkRect2D scissor{};
      scissor.extent = s.extent;
      vkCmdSetScissor(cmd, 0, 1, &scissor);

      const uint32_t dyn_offset = static_cast<uint32_t>(s.current_ubo_offset);
      vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s.pipeline_layout,
        0, 1, &s.bound_set, 1, &dyn_offset);
      UploadMatrices();
      s.frame_open = true;
    }

    void FlushFrame() {
      State& s = GetState();
      if (!s.frame_open) return;
      VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
      vkCmdEndRenderPass(cmd);
      vkEndCommandBuffer(cmd);
      s.frame_open = false;
    }

    /// Отправка кадра в очередь (после FlushFrame).
    static void SubmitFrame(bool present, bool wait_fence = false) {
      State& s = GetState();
      const uint32_t fi = static_cast<uint32_t>(s.frame_count % MaxFramesInFlight);
      VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
      VkSubmitInfo si{};
      si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
      si.waitSemaphoreCount = 1;
      si.pWaitSemaphores = &s.image_available[fi];
      si.pWaitDstStageMask = &wait_stage;
      si.commandBufferCount = 1;
      si.pCommandBuffers = &s.cmd_buffers[s.current_image];
      si.signalSemaphoreCount = present ? 1 : 0;
      si.pSignalSemaphores = present ? &s.render_finished[s.current_image] : nullptr;
      vkQueueSubmit(s.queue, 1, &si, s.fences[fi]);
      if (present) {
        VkPresentInfoKHR pi{};
        pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &s.render_finished[s.current_image];
        pi.swapchainCount = 1;
        pi.pSwapchains = &s.swapchain;
        pi.pImageIndices = &s.current_image;
        vkQueuePresentKHR(s.queue, &pi);
      }
      if (!present || wait_fence) {
        vkWaitForFences(s.device, 1, &s.fences[fi], VK_TRUE, UINT64_MAX);
      }
      s.frame_count++;
    }

  } // namespace detail

  bool Init(const BackendInitParams& params) {
    using namespace detail;
    State& s = GetState();
    if (s.init) return true;
    Display* d = static_cast<Display*>(params.native_display);
    if (!d || params.native_window == nullptr) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: native_display/native_window are required (X11)").c_str());
      return false;
    }

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Rinegine";
    app.apiVersion = VK_API_VERSION_1_0;
    const char* inst_ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_XLIB_SURFACE_EXTENSION_NAME };
    VkInstanceCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = 2;
    ici.ppEnabledExtensionNames = inst_ext;
#ifdef RG_VULKAN_VALIDATION
    const char* layer = "VK_LAYER_KHRONOS_validation";
    ici.enabledLayerCount = 1;
    ici.ppEnabledLayerNames = &layer;
#endif
    if (vkCreateInstance(&ici, nullptr, &s.instance) != VK_SUCCESS) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: vkCreateInstance failed").c_str());
      return false;
    }

    VkXlibSurfaceCreateInfoKHR sci{};
    sci.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
    sci.dpy = d;
    sci.window = static_cast<Window>(reinterpret_cast<uintptr_t>(params.native_window));
    if (vkCreateXlibSurfaceKHR(s.instance, &sci, nullptr, &s.surface) != VK_SUCCESS) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: vkCreateXlibSurfaceKHR failed").c_str());
      vkDestroyInstance(s.instance, nullptr);
      s.instance = VK_NULL_HANDLE;
      return false;
    }

    uint32_t pd_count = 0;
    vkEnumeratePhysicalDevices(s.instance, &pd_count, nullptr);
    if (pd_count == 0) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: no physical devices (install vulkan-swrast?)").c_str());
      Shutdown();
      return false;
    }
    Kernel::Array<VkPhysicalDevice> devices;
    devices.resize(pd_count);
    vkEnumeratePhysicalDevices(s.instance, &pd_count, devices.data());

    bool found = false;
    for (uint32_t i = 0; i < pd_count && !found; ++i) {
      uint32_t qf_count = 0;
      vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &qf_count, nullptr);
      Kernel::Array<VkQueueFamilyProperties> qfs;
      qfs.resize(qf_count);
      vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &qf_count, qfs.data());
      for (uint32_t q = 0; q < qf_count; ++q) {
        VkBool32 present_support = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(devices[i], q, s.surface, &present_support);
        if ((qfs[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present_support) {
          uint32_t ext_count = 0;
          vkEnumerateDeviceExtensionProperties(devices[i], nullptr, &ext_count, nullptr);
          Kernel::Array<VkExtensionProperties> exts;
          exts.resize(ext_count);
          vkEnumerateDeviceExtensionProperties(devices[i], nullptr, &ext_count, exts.data());
          bool has_swapchain = false;
          for (uint32_t e = 0; e < ext_count; ++e)
            if (Kernel::String(exts[e].extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME)
              has_swapchain = true;
          if (has_swapchain) {
            s.physical = devices[i];
            s.queue_family = q;
            found = true;
            break;
          }
        }
      }
    }
    if (!found) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: no device with graphics+present+swapchain").c_str());
      Shutdown();
      return false;
    }

    const float priority = 1.0f;
    VkDeviceQueueCreateInfo qci{};
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = s.queue_family;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;
    const char* dev_ext[1] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkDeviceCreateInfo dci{};
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = dev_ext;
    if (vkCreateDevice(s.physical, &dci, nullptr, &s.device) != VK_SUCCESS) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: vkCreateDevice failed").c_str());
      Shutdown();
      return false;
    }
    vkGetDeviceQueue(s.device, s.queue_family, 0, &s.queue);

    s.display = d;
    s.window = sci.window;
    s.width = params.width;
    s.height = params.height;
    s.vsync = params.vsync;
    s.vp_w = params.width;
    s.vp_h = params.height;

    if (!CreateSwapchain()) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: swapchain creation failed").c_str());
      Shutdown();
      return false;
    }

    // Render pass: color + depth.
    VkAttachmentDescription attachments[2]{};
    attachments[0].format = s.format;
    attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    attachments[1].format = s.depth_format;
    attachments[1].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentReference color_ref{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkAttachmentReference depth_ref{ 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &color_ref;
    subpass.pDepthStencilAttachment = &depth_ref;
    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rpi{};
    rpi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpi.attachmentCount = 2;
    rpi.pAttachments = attachments;
    rpi.subpassCount = 1;
    rpi.pSubpasses = &subpass;
    rpi.dependencyCount = 1;
    rpi.pDependencies = &dep;
    if (vkCreateRenderPass(s.device, &rpi, nullptr, &s.render_pass) != VK_SUCCESS) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: render pass creation failed").c_str());
      Shutdown();
      return false;
    }
    if (!CreateFramebuffers()) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: framebuffer creation failed").c_str());
      Shutdown();
      return false;
    }

    VkCommandPoolCreateInfo cpi{};
    cpi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpi.queueFamilyIndex = s.queue_family;
    if (vkCreateCommandPool(s.device, &cpi, nullptr, &s.cmd_pool) != VK_SUCCESS) {
      Shutdown();
      return false;
    }
    if (!CreateCommandBuffers()) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: command buffer allocation failed").c_str());
      Shutdown();
      return false;
    }

    s.image_available.resize(MaxFramesInFlight);
    s.fences.resize(MaxFramesInFlight);
    for (uint32_t i = 0; i < MaxFramesInFlight; ++i) {
      VkSemaphoreCreateInfo si{};
      si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
      vkCreateSemaphore(s.device, &si, nullptr, &s.image_available[i]);
      VkFenceCreateInfo fci{};
      fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
      fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
      vkCreateFence(s.device, &fci, nullptr, &s.fences[i]);
    }

    // Descriptor set layout: динамический UBO (binding 0) + сэмплер (binding 1).
    VkDescriptorSetLayoutBinding bindings[2]{};
    bindings[0].binding = 0;
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    bindings[1].binding = 1;
    bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo dli{};
    dli.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dli.bindingCount = 2;
    dli.pBindings = bindings;
    vkCreateDescriptorSetLayout(s.device, &dli, nullptr, &s.desc_layout);
    VkPipelineLayoutCreateInfo pli{};
    pli.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pli.setLayoutCount = 1;
    pli.pSetLayouts = &s.desc_layout;
    vkCreatePipelineLayout(s.device, &pli, nullptr, &s.pipeline_layout);
    VkDescriptorPoolSize pool_sizes[2] = {
      { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 64 },
      { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64 }
    };
    VkDescriptorPoolCreateInfo dpi{};
    dpi.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpi.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    dpi.maxSets = 64;
    dpi.poolSizeCount = 2;
    dpi.pPoolSizes = pool_sizes;
    vkCreateDescriptorPool(s.device, &dpi, nullptr, &s.desc_pool);
    VkPhysicalDeviceProperties ubo_props{};
    vkGetPhysicalDeviceProperties(s.physical, &ubo_props);
    const VkDeviceSize ubo_align = ubo_props.limits.minUniformBufferOffsetAlignment;
    s.ubo_slot_size = (sizeof(FrameUBO) + ubo_align - 1) & ~(ubo_align - 1);
    if (!CreateHostBuffer(s.ubo_slot_size * State::UboSlots, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
          s.ubo_buffer, s.ubo_memory, s.ubo_mapped)) {
      Shutdown();
      return false;
    }
    // Белая 1×1 текстура: set по умолчанию (сэмплирование выключено).
    TextureDesc dummy_desc;
    dummy_desc.width = 1;
    dummy_desc.height = 1;
    dummy_desc.format = TextureFormat::RGBA8;
    const BYTE white[4] = { 255, 255, 255, 255 };
    dummy_desc.pixels = white;
    dummy_desc.linear_filter = false;
    s.dummy_texture = CreateTexture(dummy_desc);
    if (!s.dummy_texture) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: dummy texture failed").c_str());
      Shutdown();
      return false;
    }
    s.bound_set = s.textures[s.dummy_texture - 1].set;

    for (uint32_t i = 0; i < MaxFramesInFlight; ++i) {
      if (!CreateHostBuffer(1048576, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            s.vertex_buffer[i], s.vertex_memory[i], s.vertex_mapped[i])) {
        Shutdown();
        return false;
      }
      s.vertex_capacity[i] = 1048576;
      if (!CreateHostBuffer(262144, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            s.index_buffer[i], s.index_memory[i], s.index_mapped[i])) {
        Shutdown();
        return false;
      }
      s.index_capacity[i] = 262144;
    }

    s.default_shader = CreateShader(DefaultShaderSource());
    if (s.default_shader == 0) {
      RG_LOGPOST_ERROR(Kernel::String("Vulkan::Init: default shader failed").c_str());
      Shutdown();
      return false;
    }
    s.current_shader = s.default_shader;

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(s.physical, &props);
    s.info.name = "Vulkan";
    s.info.version = Kernel::to_string(static_cast<int>(VK_VERSION_MAJOR(props.apiVersion))) + "." +
      Kernel::to_string(static_cast<int>(VK_VERSION_MINOR(props.apiVersion))) + "." +
      Kernel::to_string(static_cast<int>(VK_VERSION_PATCH(props.apiVersion)));
    s.info.vendor = Kernel::to_string(static_cast<int>(props.vendorID));
    s.info.renderer = props.deviceName;
    s.info.api_version = props.apiVersion;

    s.init = true;
    RG_LOGPOST_INFO(Kernel::String("Vulkan backend init: " + s.info.renderer).c_str());
    return true;
  }

  void Shutdown() {
    using namespace detail;
    State& s = GetState();
    if (s.device) vkDeviceWaitIdle(s.device);
    for (size_t i = 0; i < s.shaders.size(); ++i) {
      for (int t = 0; t < 6; ++t)
        if (s.shaders[i].pipelines[t]) vkDestroyPipeline(s.device, s.shaders[i].pipelines[t], nullptr);
      if (s.shaders[i].vs) vkDestroyShaderModule(s.device, s.shaders[i].vs, nullptr);
      if (s.shaders[i].fs) vkDestroyShaderModule(s.device, s.shaders[i].fs, nullptr);
    }
    s.shaders.clear();
    for (size_t i = 0; i < s.fonts.size(); ++i)
      if (s.fonts[i].face) FT_Done_Face(s.fonts[i].face);
    s.fonts.clear();
    if (s.ft) { FT_Done_FreeType(s.ft); s.ft = nullptr; }
    for (size_t i = 0; i < s.textures.size(); ++i) {
      TextureRecord& t = s.textures[i];
      if (t.sampler) vkDestroySampler(s.device, t.sampler, nullptr);
      if (t.view) vkDestroyImageView(s.device, t.view, nullptr);
      if (t.mapped) vkUnmapMemory(s.device, t.mem);
      if (t.image) vkDestroyImage(s.device, t.image, nullptr);
      if (t.mem) vkFreeMemory(s.device, t.mem, nullptr);
    }
    s.textures.clear();
    for (size_t i = 0; i < s.buffers.size(); ++i)
      DestroyHostBuffer(s.buffers[i].buf, s.buffers[i].mem, s.buffers[i].mapped);
    s.buffers.clear();
    for (uint32_t i = 0; i < MaxFramesInFlight; ++i) {
      DestroyHostBuffer(s.vertex_buffer[i], s.vertex_memory[i], s.vertex_mapped[i]);
      s.vertex_capacity[i] = 0;
      DestroyHostBuffer(s.index_buffer[i], s.index_memory[i], s.index_mapped[i]);
      s.index_capacity[i] = 0;
    }
    DestroyHostBuffer(s.ubo_buffer, s.ubo_memory, s.ubo_mapped);
    if (s.desc_pool) vkDestroyDescriptorPool(s.device, s.desc_pool, nullptr);
    if (s.pipeline_layout) vkDestroyPipelineLayout(s.device, s.pipeline_layout, nullptr);
    if (s.desc_layout) vkDestroyDescriptorSetLayout(s.device, s.desc_layout, nullptr);
    for (size_t i = 0; i < s.fences.size(); ++i)
      if (s.fences[i]) vkDestroyFence(s.device, s.fences[i], nullptr);
    for (size_t i = 0; i < s.image_available.size(); ++i)
      if (s.image_available[i]) vkDestroySemaphore(s.device, s.image_available[i], nullptr);
    s.fences.clear();
    s.image_available.clear();
    DestroySwapchainObjects();
    if (s.cmd_pool) vkDestroyCommandPool(s.device, s.cmd_pool, nullptr);
    s.cmd_pool = VK_NULL_HANDLE;
    if (s.render_pass) vkDestroyRenderPass(s.device, s.render_pass, nullptr);
    s.render_pass = VK_NULL_HANDLE;
    if (s.swapchain) vkDestroySwapchainKHR(s.device, s.swapchain, nullptr);
    s.swapchain = VK_NULL_HANDLE;
    if (s.surface) vkDestroySurfaceKHR(s.instance, s.surface, nullptr);
    s.surface = VK_NULL_HANDLE;
    if (s.device) vkDestroyDevice(s.device, nullptr);
    s.device = VK_NULL_HANDLE;
    if (s.instance) vkDestroyInstance(s.instance, nullptr);
    s.instance = VK_NULL_HANDLE;
    s = State{};
  }

  bool IsInit() { return detail::GetState().init; }
  BackendInfo GetInfo() { return detail::GetState().info; }

  void Present() {
    detail::State& s = detail::GetState();
    if (!s.init) return;
    detail::EnsureFrame();
    detail::FlushFrame();
    detail::SubmitFrame(true);
  }

  bool ReadPixels(int x, int y, uint32_t width, uint32_t height, BYTE* out_rgba) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !out_rgba || width == 0 || height == 0) return false;
    EnsureFrame();
    VkCommandBuffer cmd = s.cmd_buffers[s.current_image];
    vkCmdEndRenderPass(cmd);

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    // Render pass завершается с finalLayout = PRESENT_SRC_KHR.
    barrier.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = s.images[s.current_image];
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
      VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory staging_mem = VK_NULL_HANDLE;
    void* staging_mapped = nullptr;
    const VkDeviceSize size = static_cast<VkDeviceSize>(width) * height * 4;
    if (!CreateHostBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT, staging, staging_mem, staging_mapped)) {
      vkEndCommandBuffer(cmd);
      s.frame_open = false;
      return false;
    }
    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = { x, y, 0 };
    region.imageExtent = { width, height, 1 };
    vkCmdCopyImageToBuffer(cmd, s.images[s.current_image],
      VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging, 1, &region);

    barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    barrier.dstAccessMask = 0;
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
      VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    vkEndCommandBuffer(cmd);
    s.frame_open = false;
    SubmitFrame(true, true); // submit + present + wait fence (копия завершена)

    // Поверхность B8G8R8A8: копия даёт BGRA — приводим к RGBA8 (контракт API).
    const BYTE* src = static_cast<const BYTE*>(staging_mapped);
    const size_t pixels = static_cast<size_t>(width) * height;
    for (size_t i = 0; i < pixels; ++i) {
      out_rgba[i * 4] = src[i * 4 + 2];
      out_rgba[i * 4 + 1] = src[i * 4 + 1];
      out_rgba[i * 4 + 2] = src[i * 4];
      out_rgba[i * 4 + 3] = src[i * 4 + 3];
    }
    DestroyHostBuffer(staging, staging_mem, staging_mapped);
    return true;
  }

} // namespace Rinegine::Graphics::Vulkan