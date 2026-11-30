#pragma once
/**
 * @file
 * @brief Vulkan: helpers — память, host-буферы, компиляция GLSL (shaderc),
 * пайплайны, топологии.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    State& GetState() {
      static State state;
      return state;
    }

    /// Определение — texture.hpp (подключается позже в unity-цепочке).
    void BindCurrentSet();

    uint32_t FindMemoryType(uint32_t type_bits, VkMemoryPropertyFlags props) {
      State& s = GetState();
      VkPhysicalDeviceMemoryProperties mp;
      vkGetPhysicalDeviceMemoryProperties(s.physical, &mp);
      for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((type_bits & (1u << i)) &&
            (mp.memoryTypes[i].propertyFlags & props) == props)
          return i;
      }
      return UINT32_MAX;
    }

    bool CreateHostBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                          VkBuffer& buf, VkDeviceMemory& mem, void*& mapped) {
      State& s = GetState();
      VkBufferCreateInfo bi{};
      bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
      bi.size = size;
      bi.usage = usage;
      bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
      if (vkCreateBuffer(s.device, &bi, nullptr, &buf) != VK_SUCCESS) return false;
      VkMemoryRequirements req;
      vkGetBufferMemoryRequirements(s.device, buf, &req);
      const uint32_t mt = FindMemoryType(req.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
      if (mt == UINT32_MAX) { vkDestroyBuffer(s.device, buf, nullptr); buf = VK_NULL_HANDLE; return false; }
      VkMemoryAllocateInfo ai{};
      ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
      ai.allocationSize = req.size;
      ai.memoryTypeIndex = mt;
      if (vkAllocateMemory(s.device, &ai, nullptr, &mem) != VK_SUCCESS) {
        vkDestroyBuffer(s.device, buf, nullptr);
        buf = VK_NULL_HANDLE;
        return false;
      }
      vkBindBufferMemory(s.device, buf, mem, 0);
      vkMapMemory(s.device, mem, 0, size, 0, &mapped);
      return true;
    }

    void DestroyHostBuffer(VkBuffer& buf, VkDeviceMemory& mem, void*& mapped) {
      State& s = GetState();
      if (mapped) { vkUnmapMemory(s.device, mem); mapped = nullptr; }
      if (buf) { vkDestroyBuffer(s.device, buf, nullptr); buf = VK_NULL_HANDLE; }
      if (mem) { vkFreeMemory(s.device, mem, nullptr); mem = VK_NULL_HANDLE; }
    }

    VkShaderModule CompileGLSL(const char* src, size_t len, bool vertex) {
      State& s = GetState();
      shaderc_compiler_t compiler = shaderc_compiler_initialize();
      shaderc_compile_options_t opts = shaderc_compile_options_initialize();
      shaderc_compile_options_set_target_env(opts, shaderc_target_env_vulkan,
        shaderc_env_version_vulkan_1_0);
      shaderc_compilation_result_t result = shaderc_compile_into_spv(
        compiler, src, len,
        vertex ? shaderc_glsl_vertex_shader : shaderc_glsl_fragment_shader,
        vertex ? "rg.vert" : "rg.frag", "main", opts);
      VkShaderModule module = VK_NULL_HANDLE;
      if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) {
        RG_LOGPOST_ERROR(Kernel::String(Kernel::String("Vulkan shader compile failed: ") +
          shaderc_result_get_error_message(result)).c_str());
      }
      else {
        VkShaderModuleCreateInfo ci{};
        ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        ci.codeSize = shaderc_result_get_length(result);
        ci.pCode = reinterpret_cast<const uint32_t*>(shaderc_result_get_bytes(result));
        if (vkCreateShaderModule(s.device, &ci, nullptr, &module) != VK_SUCCESS)
          module = VK_NULL_HANDLE;
      }
      shaderc_result_release(result);
      shaderc_compile_options_release(opts);
      shaderc_compiler_release(compiler);
      return module;
    }

    VkPrimitiveTopology ToTopology(DrawMode mode) {
      switch (mode) {
        case DrawMode::Points: return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
        case DrawMode::Lines: return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        case DrawMode::LineStrip: return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
        case DrawMode::TriangleStrip: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        case DrawMode::TriangleFan: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
        default: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
      }
    }

    VkPipeline CreatePipeline(ShaderRecord& rec, VkPrimitiveTopology topology) {
      State& s = GetState();
      if (!rec.vs || !rec.fs) return VK_NULL_HANDLE;

      VkPipelineShaderStageCreateInfo stages[2]{};
      stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
      stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
      stages[0].module = rec.vs;
      stages[0].pName = "main";
      stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
      stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
      stages[1].module = rec.fs;
      stages[1].pName = "main";

      VkVertexInputBindingDescription binding{};
      binding.binding = 0;
      binding.stride = sizeof(Vertex);
      binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
      VkVertexInputAttributeDescription attrs[3]{};
      attrs[0].location = 0;
      attrs[0].binding = 0;
      attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
      attrs[0].offset = 0;
      attrs[1].location = 1;
      attrs[1].binding = 0;
      attrs[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
      attrs[1].offset = 12;
      attrs[2].location = 2;
      attrs[2].binding = 0;
      attrs[2].format = VK_FORMAT_R32G32_SFLOAT;
      attrs[2].offset = 28;
      VkPipelineVertexInputStateCreateInfo vi{};
      vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
      vi.vertexBindingDescriptionCount = 1;
      vi.pVertexBindingDescriptions = &binding;
      vi.vertexAttributeDescriptionCount = 3;
      vi.pVertexAttributeDescriptions = attrs;

      VkPipelineInputAssemblyStateCreateInfo ia{};
      ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
      ia.topology = topology;

      VkPipelineViewportStateCreateInfo vp{};
      vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
      vp.viewportCount = 1;
      vp.scissorCount = 1;

      VkPipelineRasterizationStateCreateInfo rs{};
      rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
      rs.polygonMode = VK_POLYGON_MODE_FILL;
      rs.cullMode = VK_CULL_MODE_NONE;
      // Y-flip в ClipFix меняет обход вершин — front face CW.
      rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
      rs.lineWidth = 1.0f;

      VkPipelineMultisampleStateCreateInfo ms{};
      ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
      ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

      VkPipelineDepthStencilStateCreateInfo ds{};
      ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
      ds.depthTestEnable = VK_TRUE;
      ds.depthWriteEnable = VK_TRUE;
      ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

      VkPipelineColorBlendAttachmentState cba{};
      cba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
      cba.blendEnable = VK_TRUE;
      cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
      cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      cba.colorBlendOp = VK_BLEND_OP_ADD;
      cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
      cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
      cba.alphaBlendOp = VK_BLEND_OP_ADD;
      VkPipelineColorBlendStateCreateInfo cb{};
      cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
      cb.attachmentCount = 1;
      cb.pAttachments = &cba;

      VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
      VkPipelineDynamicStateCreateInfo dy{};
      dy.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
      dy.dynamicStateCount = 2;
      dy.pDynamicStates = dyn;

      VkGraphicsPipelineCreateInfo ci{};
      ci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
      ci.stageCount = 2;
      ci.pStages = stages;
      ci.pVertexInputState = &vi;
      ci.pInputAssemblyState = &ia;
      ci.pViewportState = &vp;
      ci.pRasterizationState = &rs;
      ci.pMultisampleState = &ms;
      ci.pDepthStencilState = &ds;
      ci.pColorBlendState = &cb;
      ci.pDynamicState = &dy;
      ci.layout = s.pipeline_layout;
      ci.renderPass = s.render_pass;
      ci.subpass = 0;
      VkPipeline pipeline = VK_NULL_HANDLE;
      if (vkCreateGraphicsPipelines(s.device, VK_NULL_HANDLE, 1, &ci, nullptr, &pipeline) != VK_SUCCESS)
        return VK_NULL_HANDLE;
      return pipeline;
    }

    ShaderHandle ActiveShader() {
      State& s = GetState();
      return s.current_shader != 0 ? s.current_shader : s.default_shader;
    }

    static ShaderRecord& ShaderByHandle(ShaderHandle h) {
      static ShaderRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.shaders.size()) return invalid;
      return s.shaders[h - 1];
    }

    void UploadMatrices() {
      State& s = GetState();
      if (!s.ubo_mapped) return;
      FrameUBO ubo;
      ubo.viewProj = ClipFix() * s.projection * s.view;
      ubo.model = s.model;
      ubo.setTexture = s.ubo_setTexture;
      ubo.colorSet = s.ubo_colorSet;
      // Свой слот кольца на каждый draw: GPU исполняет команды позже, и
      // общий UBO затёрся бы последней записью кадра.
      const uint32_t slot = s.ubo_slot % State::UboSlots;
      s.current_ubo_offset = slot * s.ubo_slot_size;
      __builtin_memcpy(static_cast<BYTE*>(s.ubo_mapped) + s.current_ubo_offset,
                       &ubo, sizeof(ubo));
      ++s.ubo_slot;
      BindCurrentSet(); // переbind с новым динамическим смещением
    }

    void UploadVertices(const Vertex* verts, size_t count) {
      State& s = GetState();
      const uint32_t fi = static_cast<uint32_t>(s.frame_count % MaxFramesInFlight);
      const size_t needed = count * sizeof(Vertex);
      if (needed > s.vertex_capacity[fi]) {
        // Не влезает — рост на границе следующего кадра по high-water.
        if (needed > s.vertex_high[fi]) s.vertex_high[fi] = needed;
        return;
      }
      // Bump-аллокация: каждый draw кадра — свой диапазон (при переполнении
      // wrap на 0; ёмкость растёт по high-water mark следующего кадра).
      size_t off = (s.vertex_offset + 15) & ~static_cast<size_t>(15);
      if (off + needed > s.vertex_capacity[fi]) off = 0;
      __builtin_memcpy(static_cast<BYTE*>(s.vertex_mapped[fi]) + off, verts, needed);
      VkDeviceSize offset = off;
      vkCmdBindVertexBuffers(s.cmd_buffers[s.current_image], 0, 1, &s.vertex_buffer[fi], &offset);
      s.vertex_offset = off + needed;
      if (s.vertex_offset > s.vertex_high[fi]) s.vertex_high[fi] = s.vertex_offset;
    }

    void UploadIndices(const uint32_t* indices, size_t count) {
      State& s = GetState();
      const uint32_t fi = static_cast<uint32_t>(s.frame_count % MaxFramesInFlight);
      const size_t needed = count * sizeof(uint32_t);
      if (needed > s.index_capacity[fi]) {
        if (needed > s.index_high[fi]) s.index_high[fi] = needed;
        return;
      }
      size_t off = (s.index_offset + 3) & ~static_cast<size_t>(3);
      if (off + needed > s.index_capacity[fi]) off = 0;
      __builtin_memcpy(static_cast<BYTE*>(s.index_mapped[fi]) + off, indices, needed);
      vkCmdBindIndexBuffer(s.cmd_buffers[s.current_image], s.index_buffer[fi], off, VK_INDEX_TYPE_UINT32);
      s.index_offset = off + needed;
      if (s.index_offset > s.index_high[fi]) s.index_high[fi] = s.index_offset;
    }

    void TransitionImage(VkImage image, VkImageLayout oldL, VkImageLayout newL,
                         VkAccessFlags srcAccess, VkAccessFlags dstAccess,
                         VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage) {
      State& s = GetState();
      VkCommandBufferAllocateInfo ai{};
      ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
      ai.commandPool = s.cmd_pool;
      ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
      ai.commandBufferCount = 1;
      VkCommandBuffer cmd = VK_NULL_HANDLE;
      vkAllocateCommandBuffers(s.device, &ai, &cmd);
      VkCommandBufferBeginInfo bi{};
      bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
      bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
      vkBeginCommandBuffer(cmd, &bi);
      VkImageMemoryBarrier barrier{};
      barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
      barrier.srcAccessMask = srcAccess;
      barrier.dstAccessMask = dstAccess;
      barrier.oldLayout = oldL;
      barrier.newLayout = newL;
      barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.image = image;
      barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      barrier.subresourceRange.levelCount = 1;
      barrier.subresourceRange.layerCount = 1;
      vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
      vkEndCommandBuffer(cmd);
      VkSubmitInfo si{};
      si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
      si.commandBufferCount = 1;
      si.pCommandBuffers = &cmd;
      vkQueueSubmit(s.queue, 1, &si, VK_NULL_HANDLE);
      vkQueueWaitIdle(s.queue);
      vkFreeCommandBuffers(s.device, s.cmd_pool, 1, &cmd);
    }

  } // namespace detail
} // namespace Rinegine::Graphics::Vulkan