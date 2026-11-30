#pragma once
/**
 * @file
 * @brief Vulkan: текстуры — linear-tiling host-visible образы, сэмплеры,
 * descriptor set на текстуру (UBO binding 0 + сэмплер binding 1).
 *
 * Загрузка — memcpy в отображённую память образа (rowPitch учитывается),
 * барьер PREINITIALIZED → SHADER_READ_ONLY_OPTIMAL. Форматы:
 * R8 → R8_UNORM, RGB8 → R8G8B8_UNORM, RGBA8 → R8G8B8A8_UNORM.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    VkFormat ToVkFormat(TextureFormat fmt) {
      switch (fmt) {
        case TextureFormat::R8: return VK_FORMAT_R8_UNORM;
        case TextureFormat::RGB8: return VK_FORMAT_R8G8B8_UNORM;
        default: return VK_FORMAT_R8G8B8A8_UNORM;
      }
    }

    static uint32_t FormatChannels(TextureFormat fmt) {
      switch (fmt) {
        case TextureFormat::R8: return 1;
        case TextureFormat::RGB8: return 3;
        default: return 4;
      }
    }

    static TextureRecord& TextureByHandle(TextureHandle h) {
      static TextureRecord invalid;
      State& s = GetState();
      if (h == 0 || h > s.textures.size()) return invalid;
      return s.textures[h - 1];
    }

    /// Копия пикселей в отображённый образ с учётом rowPitch.
    static void CopyPixelsToImage(TextureRecord& rec, int x, int y,
                                  uint32_t w, uint32_t h, const BYTE* pixels) {
      State& s = GetState();
      VkImageSubresource sub{};
      sub.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      VkSubresourceLayout layout;
      vkGetImageSubresourceLayout(s.device, rec.image, &sub, &layout);
      BYTE* dst = static_cast<BYTE*>(rec.mapped) + layout.offset +
        static_cast<size_t>(y) * layout.rowPitch + static_cast<size_t>(x) * FormatChannels(rec.format);
      const uint32_t channels = FormatChannels(rec.format);
      for (uint32_t row = 0; row < h; ++row)
        __builtin_memcpy(dst + row * layout.rowPitch,
          pixels + static_cast<size_t>(row) * w * channels,
          static_cast<size_t>(w) * channels);
    }

    /// Descriptor set текстуры: UBO (binding 0) + сэмплер (binding 1).
    static VkDescriptorSet AllocTextureSet(TextureRecord& rec) {
      State& s = GetState();
      VkDescriptorSetAllocateInfo ai{};
      ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
      ai.descriptorPool = s.desc_pool;
      ai.descriptorSetCount = 1;
      ai.pSetLayouts = &s.desc_layout;
      VkDescriptorSet set = VK_NULL_HANDLE;
      if (vkAllocateDescriptorSets(s.device, &ai, &set) != VK_SUCCESS) return VK_NULL_HANDLE;
      VkDescriptorBufferInfo bi{ s.ubo_buffer, 0, sizeof(FrameUBO) };
      VkDescriptorImageInfo ii{ rec.sampler, rec.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
      VkWriteDescriptorSet writes[2]{};
      writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
      writes[0].dstSet = set;
      writes[0].dstBinding = 0;
      writes[0].descriptorCount = 1;
      writes[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
      writes[0].pBufferInfo = &bi;
      writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
      writes[1].dstSet = set;
      writes[1].dstBinding = 1;
      writes[1].descriptorCount = 1;
      writes[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
      writes[1].pImageInfo = &ii;
      vkUpdateDescriptorSets(s.device, 2, writes, 0, nullptr);
      return set;
    }

    void BindCurrentSet() {
      State& s = GetState();
      if (!s.frame_open || !s.bound_set) return;
      const uint32_t dyn_offset = static_cast<uint32_t>(s.current_ubo_offset);
      vkCmdBindDescriptorSets(s.cmd_buffers[s.current_image],
        VK_PIPELINE_BIND_POINT_GRAPHICS, s.pipeline_layout, 0, 1, &s.bound_set,
        1, &dyn_offset);
    }

  } // namespace detail

  TextureHandle CreateTexture(const TextureDesc& desc) {
    using namespace detail;
    State& s = GetState();
    if (!s.device || desc.width == 0 || desc.height == 0) return 0;
    TextureRecord rec;
    rec.width = desc.width;
    rec.height = desc.height;
    rec.format = desc.format;

    VkImageCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = ToVkFormat(desc.format);
    ici.extent = { desc.width, desc.height, 1 };
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_LINEAR;
    ici.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_PREINITIALIZED;
    if (vkCreateImage(s.device, &ici, nullptr, &rec.image) != VK_SUCCESS) return 0;
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(s.device, rec.image, &req);
    const uint32_t mt = FindMemoryType(req.memoryTypeBits,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkMemoryAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = mt;
    if (mt == UINT32_MAX ||
        vkAllocateMemory(s.device, &ai, nullptr, &rec.mem) != VK_SUCCESS) {
      vkDestroyImage(s.device, rec.image, nullptr);
      return 0;
    }
    vkBindImageMemory(s.device, rec.image, rec.mem, 0);
    vkMapMemory(s.device, rec.mem, 0, req.size, 0, &rec.mapped);

    if (desc.pixels) {
      CopyPixelsToImage(rec, 0, 0, desc.width, desc.height, desc.pixels);
    }
    else {
      // Пустая текстура: нули (для атласа шрифта).
      VkImageSubresource sub{};
      sub.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      VkSubresourceLayout layout;
      vkGetImageSubresourceLayout(s.device, rec.image, &sub, &layout);
      for (uint32_t row = 0; row < desc.height; ++row)
        __builtin_memset(static_cast<BYTE*>(rec.mapped) + layout.offset + row * layout.rowPitch,
          0, static_cast<size_t>(desc.width) * FormatChannels(desc.format));
    }
    TransitionImage(rec.image, VK_IMAGE_LAYOUT_PREINITIALIZED,
      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
      VK_ACCESS_HOST_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
      VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

    VkImageViewCreateInfo vci{};
    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image = rec.image;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = ToVkFormat(desc.format);
    vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    vci.subresourceRange.levelCount = 1;
    vci.subresourceRange.layerCount = 1;
    if (vkCreateImageView(s.device, &vci, nullptr, &rec.view) != VK_SUCCESS) {
      vkDestroyImage(s.device, rec.image, nullptr);
      vkFreeMemory(s.device, rec.mem, nullptr);
      return 0;
    }
    VkSamplerCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter = desc.linear_filter ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sci.minFilter = sci.magFilter;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = desc.repeat ? VK_SAMPLER_ADDRESS_MODE_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = sci.addressModeU;
    sci.addressModeW = sci.addressModeU;
    sci.maxLod = 1.0f;
    if (vkCreateSampler(s.device, &sci, nullptr, &rec.sampler) != VK_SUCCESS) {
      vkDestroyImageView(s.device, rec.view, nullptr);
      vkDestroyImage(s.device, rec.image, nullptr);
      vkFreeMemory(s.device, rec.mem, nullptr);
      return 0;
    }
    rec.set = AllocTextureSet(rec);
    s.textures.push_back(rec);
    return static_cast<TextureHandle>(s.textures.size());
  }

  void TextureData(TextureHandle tex, int x, int y, uint32_t width, uint32_t height, const BYTE* pixels) {
    using namespace detail;
    State& s = GetState();
    TextureRecord& rec = TextureByHandle(tex);
    if (!rec.image || !pixels || width == 0 || height == 0) return;
    CopyPixelsToImage(rec, x, y, width, height, pixels);
    TransitionImage(rec.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
      VK_ACCESS_HOST_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
      VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  }

  void BindTexture(TextureHandle tex, int) {
    using namespace detail;
    State& s = GetState();
    TextureRecord& rec = TextureByHandle(tex);
    if (rec.set) {
      s.bound_set = rec.set;
      s.ubo_setTexture = 1;
    }
    else {
      TextureRecord& dummy = TextureByHandle(s.dummy_texture);
      s.bound_set = dummy.set;
      s.ubo_setTexture = 0;
    }
    BindCurrentSet();
  }

  void DestroyTexture(TextureHandle tex) {
    using namespace detail;
    State& s = GetState();
    TextureRecord& rec = TextureByHandle(tex);
    if (!rec.image) return;
    vkDeviceWaitIdle(s.device);
    if (rec.set) vkFreeDescriptorSets(s.device, s.desc_pool, 1, &rec.set);
    if (rec.sampler) vkDestroySampler(s.device, rec.sampler, nullptr);
    if (rec.view) vkDestroyImageView(s.device, rec.view, nullptr);
    if (rec.mapped) vkUnmapMemory(s.device, rec.mem);
    vkDestroyImage(s.device, rec.image, nullptr);
    vkFreeMemory(s.device, rec.mem, nullptr);
    if (s.bound_set == rec.set) {
      TextureRecord& dummy = TextureByHandle(s.dummy_texture);
      s.bound_set = dummy.set;
      s.ubo_setTexture = 0;
    }
    rec = TextureRecord{};
  }

} // namespace Rinegine::Graphics::Vulkan