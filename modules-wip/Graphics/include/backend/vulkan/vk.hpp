#pragma once
/**
 * @file
 * @brief Vulkan: системные заголовки, внутреннее состояние и хелперы.
 *
 * Зависимости (Arch): vulkan-headers, vulkan-icd-loader, vulkan-swrast
 * (софтверный драйвер llvmpipe для headless-тестов), shaderc
 * (libshaderc_shared — runtime-компиляция GLSL → SPIR-V).
 *
 * Поверхность платформенная: VK_KHR_xlib_surface (Linux),
 * VK_KHR_win32_surface (Win32), VK_KHR_android_surface (Android) —
 * см. detail::PlatformSurfaceExtension / CreatePlatformSurface.
 *
 * Конвенции: универсальный API принимает матрицы в GL-конвенции
 * (z ∈ [-1,1], Y вверх); бэкенд сам приводит их к Vulkan (Y-flip +
 * z ∈ [0,1]) при загрузке в UBO — см. detail::ClipFix.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include <vulkan/vulkan.h>
#if defined(_WIN32)
  // Win32-поверхность (VK_KHR_win32_surface).
  #include <windows.h>
  #include <vulkan/vulkan_win32.h>
#elif defined(__ANDROID__)
  // Android-поверхность (VK_KHR_android_surface).
  #include <android/native_window.h>
  #include <vulkan/vulkan_android.h>
#else
  // Desktop-Linux: Xlib-поверхность (VK_KHR_xlib_surface).
  #include <vulkan/vulkan_xlib.h>
#endif
#include <shaderc/shaderc.h>

namespace Rinegine::Graphics::Vulkan {
  namespace detail {

    /// Имя платформенного расширения поверхности (VK_KHR_*_surface).
    inline const char* PlatformSurfaceExtension() {
#if defined(_WIN32)
      return VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
#elif defined(__ANDROID__)
      return VK_KHR_ANDROID_SURFACE_EXTENSION_NAME;
#else
      return VK_KHR_XLIB_SURFACE_EXTENSION_NAME;
#endif
    }

    /// Создать платформенную поверхность на нативном окне.
    /// Win32: native_display=HINSTANCE, native_window=HWND.
    /// Android: native_window=ANativeWindow*. Linux: Display* + Window.
    inline bool CreatePlatformSurface(VkInstance inst, const BackendInitParams& p,
                                      VkSurfaceKHR& out) {
#if defined(_WIN32)
      VkWin32SurfaceCreateInfoKHR sci{};
      sci.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
      sci.hinstance = static_cast<HINSTANCE>(p.native_display);
      sci.hwnd = static_cast<HWND>(p.native_window);
      return vkCreateWin32SurfaceKHR(inst, &sci, nullptr, &out) == VK_SUCCESS;
#elif defined(__ANDROID__)
      VkAndroidSurfaceCreateInfoKHR sci{};
      sci.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
      sci.window = static_cast<ANativeWindow*>(p.native_window);
      return vkCreateAndroidSurfaceKHR(inst, &sci, nullptr, &out) == VK_SUCCESS;
#else
      VkXlibSurfaceCreateInfoKHR sci{};
      sci.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
      sci.dpy = static_cast<Display*>(p.native_display);
      sci.window = static_cast<Window>(reinterpret_cast<uintptr_t>(p.native_window));
      return vkCreateXlibSurfaceKHR(inst, &sci, nullptr, &out) == VK_SUCCESS;
#endif
    }

    inline constexpr uint32_t MaxFramesInFlight = 2;

    /// Запись шейдера: SPIR-V модули + пайплайны по топологиям (лениво).
    struct ShaderRecord {
      VkShaderModule vs = VK_NULL_HANDLE; ///< вершинный модуль
      VkShaderModule fs = VK_NULL_HANDLE; ///< фрагментный модуль
      VkPipeline pipelines[6] = {};       ///< по DrawMode (0 = не создан)
    };

    /// Запись GPU-буфера.
    struct BufferRecord {
      VkBuffer buf = VK_NULL_HANDLE;   ///< буфер (null = запись свободна)
      VkDeviceMemory mem = VK_NULL_HANDLE; ///< память
      void* mapped = nullptr;          ///< отображение
      size_t bytes = 0;                ///< размер данных
      BufferTarget target = BufferTarget::Vertex; ///< назначение
    };

    /// Запись текстуры (linear-tiling host-visible образ + сэмплер + set).
    struct TextureRecord {
      VkImage image = VK_NULL_HANDLE;       ///< образ
      VkDeviceMemory mem = VK_NULL_HANDLE;  ///< память
      void* mapped = nullptr;               ///< отображение памяти
      VkImageView view = VK_NULL_HANDLE;    ///< представление
      VkSampler sampler = VK_NULL_HANDLE;   ///< сэмплер
      VkDescriptorSet set = VK_NULL_HANDLE; ///< descriptor set (UBO+сэмплер)
      uint32_t width = 0, height = 0;       ///< размер
      TextureFormat format = TextureFormat::RGBA8; ///< формат
    };

    /// Растеризованный глиф в атласе шрифта.
    struct GlyphRecord {
      uint32_t cp = 0;               ///< кодпоинт
      float u0 = 0, v0 = 0, u1 = 0, v1 = 0; ///< uv в атласе
      int width = 0, height = 0;     ///< размер растра
      int bearing_x = 0, bearing_y = 0; ///< смещения
      float advance = 0;             ///< шаг по X
    };

    /// Запись шрифта (FreeType + атлас).
    struct FontRecord {
      FT_Face face = nullptr;        ///< FreeType face
      TextureHandle atlas = 0;       ///< атлас R8
      uint32_t pixel_height = 0;     ///< кегль
      Kernel::Array<GlyphRecord> glyphs; ///< кэш глифов
      int pen_x = 0, pen_y = 0, row_h = 0; ///< упаковка атласа
    };

    /// Uniform-блок кадра (общий для всех шейдеров).
    struct FrameUBO {
      mat4 viewProj;   ///< clipFix * projection * view
      mat4 model;      ///< модельная матрица
      int setTexture;  ///< флаг сэмплирования (этап текстур)
      int colorSet;    ///< режим цвета (этап текстур)
    };

    /// Внутреннее состояние бэкенда.
    struct State {
      bool init = false;
      void* native_display = nullptr; ///< платформенный дисплей (Display*/HINSTANCE)
      void* native_window = nullptr;  ///< платформенное окно (Window/HWND/ANativeWindow*)
      uint32_t width = 0, height = 0;
      bool vsync = true;
      BackendInfo info;

      VkInstance instance = VK_NULL_HANDLE;
      VkPhysicalDevice physical = VK_NULL_HANDLE;
      VkDevice device = VK_NULL_HANDLE;
      VkQueue queue = VK_NULL_HANDLE;
      uint32_t queue_family = 0;
      VkSurfaceKHR surface = VK_NULL_HANDLE;
      VkSwapchainKHR swapchain = VK_NULL_HANDLE;
      VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
      VkExtent2D extent = { 0, 0 };
      Kernel::Array<VkImage> images;
      Kernel::Array<VkImageView> views;
      VkFormat depth_format = VK_FORMAT_D32_SFLOAT;
      Kernel::Array<VkImage> depth_images;
      Kernel::Array<VkDeviceMemory> depth_memories;
      Kernel::Array<VkImageView> depth_views;
      Kernel::Array<VkFramebuffer> framebuffers;
      VkRenderPass render_pass = VK_NULL_HANDLE;
      VkCommandPool cmd_pool = VK_NULL_HANDLE;
      Kernel::Array<VkCommandBuffer> cmd_buffers;
      Kernel::Array<VkSemaphore> image_available;  ///< per frame-in-flight
      Kernel::Array<VkSemaphore> render_finished;  ///< per swapchain image
      Kernel::Array<VkFence> fences;               ///< per frame-in-flight
      uint64_t frame_count = 0;
      uint32_t current_image = 0;
      bool frame_open = false;

      VkDescriptorSetLayout desc_layout = VK_NULL_HANDLE;
      VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
      VkDescriptorPool desc_pool = VK_NULL_HANDLE;
      VkBuffer ubo_buffer = VK_NULL_HANDLE;
      VkDeviceMemory ubo_memory = VK_NULL_HANDLE;
      void* ubo_mapped = nullptr;

      /// Вершинные staging-буферы: по одному на frame-in-flight (без гонок).
      VkBuffer vertex_buffer[MaxFramesInFlight] = {};
      VkDeviceMemory vertex_memory[MaxFramesInFlight] = {};
      void* vertex_mapped[MaxFramesInFlight] = {};
      size_t vertex_capacity[MaxFramesInFlight] = {}; ///< байт
      /// Индексные staging-буферы (DrawMesh).
      VkBuffer index_buffer[MaxFramesInFlight] = {};
      VkDeviceMemory index_memory[MaxFramesInFlight] = {};
      void* index_mapped[MaxFramesInFlight] = {};
      size_t index_capacity[MaxFramesInFlight] = {}; ///< байт

      /// Кольцо UBO: каждый draw кадра получает свой слот (динамический
      /// descriptor), иначе последняя UploadMatrices затёрла бы матрицы
      /// всех предыдущих draw'ов кадра при исполнении на GPU.
      static constexpr uint32_t UboSlots = 256;
      VkDeviceSize ubo_slot_size = 0;      ///< sizeof(FrameUBO), выровненный
      uint32_t ubo_slot = 0;               ///< следующий слот в кадре
      VkDeviceSize current_ubo_offset = 0; ///< динамическое смещение привязки
      /// Bump-указатели staging-буферов внутри кадра (каждый draw — свой
      /// диапазон; рост буфера — только на границе кадра по high-water).
      size_t vertex_offset = 0;
      size_t index_offset = 0;
      size_t vertex_high[MaxFramesInFlight] = {};
      size_t index_high[MaxFramesInFlight] = {};

      Kernel::Array<ShaderRecord> shaders; ///< хэндл = индекс+1
      Kernel::Array<BufferRecord> buffers; ///< хэндл = индекс+1
      Kernel::Array<TextureRecord> textures; ///< хэндл = индекс+1
      Kernel::Array<FontRecord> fonts;   ///< хэндл = индекс+1
      FT_Library ft = nullptr;           ///< FreeType
      ShaderHandle text_shader = 0;      ///< шейдер текста
      ShaderHandle current_shader = 0;
      ShaderHandle default_shader = 0;
      VkDescriptorSet bound_set = VK_NULL_HANDLE; ///< активный set (текстура)
      TextureHandle dummy_texture = 0;   ///< белая 1×1 для set по умолчанию

      mat4 model;
      mat4 view;
      mat4 projection;
      MatrixMode matrix_mode = MatrixMode::Projection;
      Kernel::vec4<float> clear_color = { 0, 0, 0, 1 };
      bool clear_depth = true;
      int ubo_setTexture = 0;            ///< флаг сэмплирования (этап текстур)
      int ubo_colorSet = 0;              ///< режим цвета (этап текстур)
      int vp_x = 0, vp_y = 0;            ///< viewport
      uint32_t vp_w = 0, vp_h = 0;
    };

    State& GetState();

    /// Матрица перевода GL clip-space в Vulkan: Y-flip + z [-1,1]→[0,1].
    constexpr mat4 ClipFix() {
      mat4 out;
      out.m[1][1] = -1.0f;
      out.m[2][2] = 0.5f;
      out.m[3][2] = 0.5f;
      return out;
    }

    /// Индекс типа памяти с заданными флагами.
    uint32_t FindMemoryType(uint32_t type_bits, VkMemoryPropertyFlags props);
    /// Создать host-visible буфер с постоянно отображённой памятью.
    bool CreateHostBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                          VkBuffer& buf, VkDeviceMemory& mem, void*& mapped);
    /// Освободить буфер с памятью.
    void DestroyHostBuffer(VkBuffer& buf, VkDeviceMemory& mem, void*& mapped);
    /// Компиляция GLSL → SPIR-V модуль (shaderc); VK_NULL_HANDLE при ошибке.
    VkShaderModule CompileGLSL(const char* src, size_t len, bool vertex);
    /// Создать graphics pipeline для шейдера и топологии.
    VkPipeline CreatePipeline(ShaderRecord& rec, VkPrimitiveTopology topology);
    /// Начать кадр (acquire + begin command buffer + render pass).
    void EnsureFrame();
    /// Загрузить матрицы в UBO.
    void UploadMatrices();
    /// Активный шейдер.
    ShaderHandle ActiveShader();
    /// Записать вершины в staging-буфер (с ростом) и привязать.
    void UploadVertices(const Vertex* verts, size_t count);
    /// Записать индексы в staging-буфер кадра и привязать.
    void UploadIndices(const uint32_t* indices, size_t count);
    /// Топология D3D11-аналог: VkPrimitiveTopology из DrawMode.
    VkPrimitiveTopology ToTopology(DrawMode mode);
    /// Барьер layout образа (one-time submit).
    void TransitionImage(VkImage image, VkImageLayout oldL, VkImageLayout newL,
                         VkAccessFlags srcAccess, VkAccessFlags dstAccess,
                         VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage);
    /// VkFormat из формата текстуры.
    VkFormat ToVkFormat(TextureFormat fmt);
    /// Привязать активный descriptor set к кадру.
    void BindCurrentSet();
    /// Завершить и отправить текущий кадр (без present).
    void FlushFrame();

  } // namespace detail
} // namespace Rinegine::Graphics::Vulkan
