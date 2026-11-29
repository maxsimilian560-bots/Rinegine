#pragma once
/**
 * @file
 * @brief DirectX: системные заголовки и внутреннее состояние (только Win32).
 *
 * Этап 1: Direct3D 11 (D3D11CreateDevice + DXGI swapchain, HLSL через
 * D3DCompile). Direct3D 12 — следующий этап (RG_DX12).
 *
 * На не-Windows платформах бэкенд — заглушка (Init возвращает false);
 * реальная реализация compile-тестируется MinGW (см. tests README).
 *
 * Конвенции: матрицы принимаются в GL-конвенции и приводятся к DirectX
 * (Y-flip + z ∈ [0,1]) тем же ClipFix, что в Vulkan. HLSL cbuffer хранит
 * float4x4 column-major (упаковка по умолчанию) — прямой memcpy mat4.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#if defined(_WIN32)
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <d3d11.h>
  #include <dxgi.h>
  #include <d3dcompiler.h>
#endif

namespace Rinegine::Graphics::DirectX {
#if defined(_WIN32)
  namespace detail {

    /// Запись шейдера (HLSL → bytecode).
    struct ShaderRecord {
      ID3D11VertexShader* vs = nullptr; ///< вершинный шейдер
      ID3D11PixelShader* ps = nullptr;  ///< пиксельный шейдер
      ID3D11InputLayout* layout = nullptr; ///< входной layout
    };

    /// Uniform-блок кадра (совпадает по layout с Vulkan FrameUBO).
    struct FrameCB {
      mat4 viewProj;   ///< clipFix * projection * view
      mat4 model;      ///< модельная матрица
      int setTexture;  ///< флаг сэмплирования (этап текстур)
      int colorSet;    ///< режим цвета (этап текстур)
    };

    /// Внутреннее состояние бэкенда.
    struct State {
      bool init = false;
      HWND window = nullptr;
      uint32_t width = 0, height = 0;
      bool vsync = true;
      BackendInfo info;

      ID3D11Device* device = nullptr;
      ID3D11DeviceContext* context = nullptr;
      IDXGISwapChain* swapchain = nullptr;
      ID3D11RenderTargetView* rtv = nullptr;
      ID3D11Texture2D* depth = nullptr;
      ID3D11DepthStencilView* dsv = nullptr;
      ID3D11Buffer* cbuffer = nullptr;
      ID3D11Buffer* vbuffer = nullptr;
      size_t vbuffer_capacity = 0;
      ID3D11RasterizerState* rasterizer = nullptr;
      ID3D11BlendState* blend = nullptr;
      ID3D11DepthStencilState* depth_state = nullptr;

      Kernel::Array<ShaderRecord> shaders; ///< хэндл = индекс+1
      ShaderHandle current_shader = 0;
      ShaderHandle default_shader = 0;

      mat4 model;
      mat4 view;
      mat4 projection;
      MatrixMode matrix_mode = MatrixMode::Projection;
      Kernel::vec4<float> clear_color = { 0, 0, 0, 1 };
      int vp_x = 0, vp_y = 0;
      uint32_t vp_w = 0, vp_h = 0;
    };

    State& GetState();
    /// Матрица перевода GL clip-space в DirectX (Y-flip + z [0,1]).
    constexpr mat4 ClipFix() {
      mat4 out;
      out.m[1][1] = -1.0f;
      out.m[2][2] = 0.5f;
      out.m[3][2] = 0.5f;
      return out;
    }
    /// Компиляция HLSL стадии; nullptr при ошибке (лог в Debug).
    ID3DBlob* CompileHLSL(const char* src, size_t len, const char* entry,
                          const char* profile);
    /// Создать input layout для стандартного Vertex.
    ID3D11InputLayout* CreateInputLayout(ID3DBlob* vs_bytecode);
    /// Загрузить матрицы в cbuffer.
    void UploadMatrices();
    /// Активный шейдер.
    ShaderHandle ActiveShader();
    /// Записать вершины в динамический буфер (с ростом).
    void UploadVertices(const Vertex* verts, size_t count);
    /// Топология D3D11 из DrawMode.
    D3D11_PRIMITIVE_TOPOLOGY ToTopology(DrawMode mode);

  } // namespace detail
#endif // _WIN32
} // namespace Rinegine::Graphics::DirectX