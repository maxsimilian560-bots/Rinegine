#pragma once
/**
 * @file
 * @brief DirectX: реализация Direct3D 11 (Win32).
 *
 * HLSL-шейдеры компилируются D3DCompile (vs_4_0/ps_4_0). Матрицы —
 * GL-конвенция с авто-конверсией ClipFix (Y-flip + z [0,1]). cbuffer
 * column-major (упаковка HLSL по умолчанию) — прямой memcpy mat4.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::DirectX {
  namespace detail {

    State& GetState() {
      static State state;
      return state;
    }

    ID3DBlob* CompileHLSL(const char* src, size_t len, const char* entry,
                          const char* profile) {
      ID3DBlob* blob = nullptr;
      ID3DBlob* errors = nullptr;
      const HRESULT hr = D3DCompile(src, len, nullptr, nullptr, nullptr,
        entry, profile, D3DCOMPILE_ENABLE_STRICTNESS, 0, &blob, &errors);
      if (FAILED(hr)) {
        if (errors) {
          RG_LOGPOST_ERROR(Kernel::String(Kernel::String("DirectX HLSL compile failed: ") +
            static_cast<const char*>(errors->GetBufferPointer())).c_str());
          errors->Release();
        }
        else {
          RG_LOGPOST_ERROR(Kernel::String("DirectX HLSL compile failed").c_str());
        }
        return nullptr;
      }
      if (errors) errors->Release();
      return blob;
    }

    ID3D11InputLayout* CreateInputLayout(ID3DBlob* vs_bytecode) {
      State& s = GetState();
      const D3D11_INPUT_ELEMENT_DESC desc[3] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 28, D3D11_INPUT_PER_VERTEX_DATA, 0 }
      };
      ID3D11InputLayout* layout = nullptr;
      if (FAILED(s.device->CreateInputLayout(desc, 3,
            vs_bytecode->GetBufferPointer(), vs_bytecode->GetBufferSize(), &layout)))
        return nullptr;
      return layout;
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
      if (!s.cbuffer) return;
      D3D11_MAPPED_SUBRESOURCE mapped;
      if (FAILED(s.context->Map(s.cbuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        return;
      FrameCB cb;
      cb.viewProj = ClipFix() * s.projection * s.view;
      cb.model = s.model;
      cb.setTexture = 0;
      cb.colorSet = 0;
      __builtin_memcpy(mapped.pData, &cb, sizeof(cb));
      s.context->Unmap(s.cbuffer, 0);
    }

    void UploadVertices(const Vertex* verts, size_t count) {
      State& s = GetState();
      const size_t needed = count * sizeof(Vertex);
      if (needed > s.vbuffer_capacity) {
        if (s.vbuffer) { s.vbuffer->Release(); s.vbuffer = nullptr; }
        size_t cap = s.vbuffer_capacity ? s.vbuffer_capacity : 65536;
        while (cap < needed) cap *= 2;
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(cap);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(s.device->CreateBuffer(&bd, nullptr, &s.vbuffer))) {
          s.vbuffer_capacity = 0;
          return;
        }
        s.vbuffer_capacity = cap;
      }
      D3D11_MAPPED_SUBRESOURCE mapped;
      if (FAILED(s.context->Map(s.vbuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        return;
      __builtin_memcpy(mapped.pData, verts, needed);
      s.context->Unmap(s.vbuffer, 0);
      const UINT stride = sizeof(Vertex);
      const UINT offset = 0;
      s.context->IASetVertexBuffers(0, 1, &s.vbuffer, &stride, &offset);
    }

    D3D11_PRIMITIVE_TOPOLOGY ToTopology(DrawMode mode) {
      switch (mode) {
        case DrawMode::Points: return D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;
        case DrawMode::Lines: return D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
        case DrawMode::LineStrip: return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
        case DrawMode::TriangleStrip: return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
        default: return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
      }
    }

    static mat4& CurrentSlot(State& s) {
      switch (s.matrix_mode) {
        case MatrixMode::Model: return s.model;
        case MatrixMode::View: return s.view;
        default: return s.projection;
      }
    }

  } // namespace detail

  ShaderSource DefaultShaderSource() {
    ShaderSource out;
    out.vertex =
      "cbuffer Frame : register(b0) {\n"
      "  float4x4 viewProj;\n"
      "  float4x4 model;\n"
      "  int setTexture;\n"
      "  int ColorSet;\n"
      "};\n"
      "struct VSIn { float3 pos : POSITION; float4 color : COLOR; float2 uv : TEXCOORD; };\n"
      "struct PSIn { float4 pos : SV_POSITION; float4 color : COLOR; float2 uv : TEXCOORD; };\n"
      "PSIn VSMain(VSIn i) {\n"
      "  PSIn o;\n"
      "  o.pos = mul(viewProj, mul(model, float4(i.pos, 1.0)));\n"
      "  o.color = i.color;\n"
      "  o.uv = i.uv;\n"
      "  return o;\n"
      "}\n";
    out.fragment =
      "struct PSIn { float4 pos : SV_POSITION; float4 color : COLOR; float2 uv : TEXCOORD; };\n"
      "float4 PSMain(PSIn i) : SV_TARGET {\n"
      "  return i.color;\n"
      "}\n";
    return out;
  }

  bool Init(const BackendInitParams& params) {
    using namespace detail;
    State& s = GetState();
    if (s.init) return true;
    HWND hwnd = static_cast<HWND>(params.native_window);
    if (!hwnd) {
      RG_LOGPOST_ERROR(Kernel::String("DirectX::Init: native_window (HWND) is required").c_str());
      return false;
    }

    const D3D_FEATURE_LEVEL levels[3] = {
      D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
    };
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
      D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 3, D3D11_SDK_VERSION,
      &s.device, nullptr, &s.context);
    if (FAILED(hr)) {
      // WARP — софтверный рендерер (аналог llvmpipe для тестов на Windows).
      hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 3, D3D11_SDK_VERSION,
        &s.device, nullptr, &s.context);
    }
    if (FAILED(hr)) {
      RG_LOGPOST_ERROR(Kernel::String("DirectX::Init: D3D11CreateDevice failed").c_str());
      return false;
    }

    IDXGIFactory* factory = nullptr;
    if (FAILED(CreateDXGIFactory(__uuidof(IDXGIFactory),
          reinterpret_cast<void**>(&factory)))) {
      RG_LOGPOST_ERROR(Kernel::String("DirectX::Init: CreateDXGIFactory failed").c_str());
      Shutdown();
      return false;
    }
    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferDesc.Width = params.width;
    scd.BufferDesc.Height = params.height;
    scd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.SampleDesc.Count = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount = 2;
    scd.OutputWindow = hwnd;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    hr = factory->CreateSwapChain(s.device, &scd, &s.swapchain);
    factory->Release();
    if (FAILED(hr)) {
      RG_LOGPOST_ERROR(Kernel::String("DirectX::Init: CreateSwapChain failed").c_str());
      Shutdown();
      return false;
    }

    ID3D11Texture2D* backbuffer = nullptr;
    if (FAILED(s.swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D),
          reinterpret_cast<void**>(&backbuffer)))) {
      Shutdown();
      return false;
    }
    hr = s.device->CreateRenderTargetView(backbuffer, nullptr, &s.rtv);
    backbuffer->Release();
    if (FAILED(hr)) { Shutdown(); return false; }

    D3D11_TEXTURE2D_DESC dd{};
    dd.Width = params.width;
    dd.Height = params.height;
    dd.MipLevels = 1;
    dd.ArraySize = 1;
    dd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dd.SampleDesc.Count = 1;
    dd.Usage = D3D11_USAGE_DEFAULT;
    dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    if (FAILED(s.device->CreateTexture2D(&dd, nullptr, &s.depth)) ||
        FAILED(s.device->CreateDepthStencilView(s.depth, nullptr, &s.dsv))) {
      Shutdown();
      return false;
    }
    s.context->OMSetRenderTargets(1, &s.rtv, s.dsv);

    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.FrontCounterClockwise = FALSE; // Y-flip: CW — лицевая
    rd.DepthClipEnable = TRUE;
    s.device->CreateRasterizerState(&rd, &s.rasterizer);
    s.context->RSSetState(s.rasterizer);

    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    s.device->CreateBlendState(&bd, &s.blend);
    s.context->OMSetBlendState(s.blend, nullptr, 0xFFFFFFFF);

    D3D11_DEPTH_STENCIL_DESC dsd{};
    dsd.DepthEnable = TRUE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    s.device->CreateDepthStencilState(&dsd, &s.depth_state);
    s.context->OMSetDepthStencilState(s.depth_state, 0);

    D3D11_BUFFER_DESC cbd{};
    cbd.ByteWidth = sizeof(FrameCB);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(s.device->CreateBuffer(&cbd, nullptr, &s.cbuffer))) {
      Shutdown();
      return false;
    }

    s.window = hwnd;
    s.width = params.width;
    s.height = params.height;
    s.vsync = params.vsync;
    s.vp_w = params.width;
    s.vp_h = params.height;
    SetViewport(0, 0, params.width, params.height);

    s.default_shader = CreateShader(DefaultShaderSource());
    if (s.default_shader == 0) {
      RG_LOGPOST_ERROR(Kernel::String("DirectX::Init: default shader failed").c_str());
      Shutdown();
      return false;
    }
    s.current_shader = s.default_shader;

    s.info.name = "DirectX";
    s.info.version = "11";
    s.info.renderer = "D3D11";
    IDXGIAdapter* adapter = nullptr;
    if (SUCCEEDED(s.swapchain->GetParent(__uuidof(IDXGIAdapter),
          reinterpret_cast<void**>(&adapter)))) {
      DXGI_ADAPTER_DESC adesc;
      if (SUCCEEDED(adapter->GetDesc(&adesc))) {
        char name[128];
        WideCharToMultiByte(CP_UTF8, 0, adesc.Description, -1, name, sizeof(name), nullptr, nullptr);
        s.info.renderer = name;
      }
      adapter->Release();
    }
    s.info.api_version = 11;

    s.init = true;
    RG_LOGPOST_INFO(Kernel::String("DirectX backend init: " + s.info.renderer).c_str());
    return true;
  }

  void Shutdown() {
    using namespace detail;
    State& s = GetState();
    if (s.context) s.context->ClearState();
    for (size_t i = 0; i < s.shaders.size(); ++i) {
      if (s.shaders[i].vs) s.shaders[i].vs->Release();
      if (s.shaders[i].ps) s.shaders[i].ps->Release();
      if (s.shaders[i].layout) s.shaders[i].layout->Release();
    }
    s.shaders.clear();
    if (s.vbuffer) { s.vbuffer->Release(); s.vbuffer = nullptr; }
    s.vbuffer_capacity = 0;
    if (s.cbuffer) { s.cbuffer->Release(); s.cbuffer = nullptr; }
    if (s.depth_state) { s.depth_state->Release(); s.depth_state = nullptr; }
    if (s.blend) { s.blend->Release(); s.blend = nullptr; }
    if (s.rasterizer) { s.rasterizer->Release(); s.rasterizer = nullptr; }
    if (s.dsv) { s.dsv->Release(); s.dsv = nullptr; }
    if (s.depth) { s.depth->Release(); s.depth = nullptr; }
    if (s.rtv) { s.rtv->Release(); s.rtv = nullptr; }
    if (s.swapchain) { s.swapchain->Release(); s.swapchain = nullptr; }
    if (s.context) { s.context->Release(); s.context = nullptr; }
    if (s.device) { s.device->Release(); s.device = nullptr; }
    s = State{};
  }

  bool IsInit() { return detail::GetState().init; }
  BackendInfo GetInfo() { return detail::GetState().info; }

  ShaderHandle CreateShader(const ShaderSource& src) {
    using namespace detail;
    State& s = GetState();
    if (!s.device) return 0;
    ID3DBlob* vs_blob = CompileHLSL(src.vertex.c_str(), src.vertex.size(), "VSMain", "vs_4_0");
    if (!vs_blob) return 0;
    ID3DBlob* ps_blob = CompileHLSL(src.fragment.c_str(), src.fragment.size(), "PSMain", "ps_4_0");
    if (!ps_blob) { vs_blob->Release(); return 0; }
    ShaderRecord rec;
    HRESULT hr = s.device->CreateVertexShader(vs_blob->GetBufferPointer(),
      vs_blob->GetBufferSize(), nullptr, &rec.vs);
    if (SUCCEEDED(hr))
      hr = s.device->CreatePixelShader(ps_blob->GetBufferPointer(),
        ps_blob->GetBufferSize(), nullptr, &rec.ps);
    if (SUCCEEDED(hr))
      rec.layout = CreateInputLayout(vs_blob);
    vs_blob->Release();
    ps_blob->Release();
    if (FAILED(hr) || !rec.layout) {
      if (rec.vs) rec.vs->Release();
      if (rec.ps) rec.ps->Release();
      if (rec.layout) rec.layout->Release();
      return 0;
    }
    s.shaders.push_back(rec);
    return static_cast<ShaderHandle>(s.shaders.size());
  }

  bool RecompileShader(ShaderHandle sh, const ShaderSource& src) {
    using namespace detail;
    State& s = GetState();
    ShaderRecord& rec = ShaderByHandle(sh);
    if (!rec.vs) return false;
    ID3DBlob* vs_blob = CompileHLSL(src.vertex.c_str(), src.vertex.size(), "VSMain", "vs_4_0");
    if (!vs_blob) return false;
    ID3DBlob* ps_blob = CompileHLSL(src.fragment.c_str(), src.fragment.size(), "PSMain", "ps_4_0");
    if (!ps_blob) { vs_blob->Release(); return false; }
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    HRESULT hr = s.device->CreateVertexShader(vs_blob->GetBufferPointer(),
      vs_blob->GetBufferSize(), nullptr, &vs);
    if (SUCCEEDED(hr))
      hr = s.device->CreatePixelShader(ps_blob->GetBufferPointer(),
        ps_blob->GetBufferSize(), nullptr, &ps);
    if (SUCCEEDED(hr))
      layout = CreateInputLayout(vs_blob);
    vs_blob->Release();
    ps_blob->Release();
    if (FAILED(hr) || !layout) {
      if (vs) vs->Release();
      if (ps) ps->Release();
      if (layout) layout->Release();
      return false;
    }
    rec.vs->Release();
    rec.ps->Release();
    rec.layout->Release();
    rec.vs = vs;
    rec.ps = ps;
    rec.layout = layout;
    return true;
  }

  void UseShader(ShaderHandle sh) {
    detail::State& s = detail::GetState();
    const ShaderHandle target = sh != 0 ? sh : s.default_shader;
    if (!detail::ShaderByHandle(target).vs) return;
    s.current_shader = target;
  }

  void DestroyShader(ShaderHandle sh) {
    using namespace detail;
    State& s = GetState();
    ShaderRecord& rec = ShaderByHandle(sh);
    if (!rec.vs) return;
    rec.vs->Release();
    rec.ps->Release();
    rec.layout->Release();
    rec = ShaderRecord{};
    if (s.current_shader == sh) s.current_shader = 0;
  }

  void SetUniformMat4(ShaderHandle, const char* name, const mat4& m) {
    detail::State& s = detail::GetState();
    const Kernel::String n(name);
    if (n == "modelMat") s.model = m;
    else if (n == "viewMat") s.view = m;
    else if (n == "projMat") s.projection = m;
    else RG_LOGPOST_WARN(Kernel::String(Kernel::String("DirectX: uniform mat4 '") + name + "' not supported yet (stage 2)").c_str());
  }
  void SetUniformVec4(ShaderHandle, const char* name, Kernel::vec4<float>) {
    RG_LOGPOST_WARN(Kernel::String(Kernel::String("DirectX: uniform vec4 '") + name + "' not supported yet (stage 2)").c_str());
  }
  void SetUniformFloat(ShaderHandle, const char* name, float) {
    RG_LOGPOST_WARN(Kernel::String(Kernel::String("DirectX: uniform float '") + name + "' not supported yet (stage 2)").c_str());
  }
  void SetUniformInt(ShaderHandle, const char* name, int v) {
    const Kernel::String n(name);
    if (n != "setTexture" && n != "ColorSet")
      RG_LOGPOST_WARN(Kernel::String(Kernel::String("DirectX: uniform int '") + name + "' not supported yet (stage 2)").c_str());
    (void)v; // флаги — этап текстур
  }

  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !vertices || count == 0) return;
    ShaderRecord& rec = ShaderByHandle(ActiveShader());
    if (!rec.vs) return;
    s.context->IASetInputLayout(rec.layout);
    s.context->VSSetShader(rec.vs, nullptr, 0);
    s.context->PSSetShader(rec.ps, nullptr, 0);
    s.context->VSSetConstantBuffers(0, 1, &s.cbuffer);
    UploadMatrices();
    if (mode == DrawMode::TriangleFan) {
      // D3D11 не поддерживает веер — разворачиваем на CPU.
      Kernel::Array<Vertex> expanded;
      expanded.resize((count - 2) * 3);
      for (size_t i = 0; i + 2 < count; ++i) {
        expanded[i * 3] = vertices[0];
        expanded[i * 3 + 1] = vertices[i + 1];
        expanded[i * 3 + 2] = vertices[i + 2];
      }
      s.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      UploadVertices(expanded.data(), expanded.size());
      s.context->Draw(static_cast<UINT>(expanded.size()), 0);
      return;
    }
    s.context->IASetPrimitiveTopology(ToTopology(mode));
    UploadVertices(vertices, count);
    s.context->Draw(static_cast<UINT>(count), 0);
  }

  void DrawMesh(const Mesh& mesh) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || mesh.vertices.empty()) return;
    if (mesh.indices.empty()) {
      DrawPolygons(DrawMode::Triangles, mesh.vertices.data(), mesh.vertices.size());
      return;
    }
    Kernel::Array<Vertex> expanded;
    expanded.resize(mesh.indices.size());
    for (size_t i = 0; i < mesh.indices.size(); ++i)
      expanded[i] = mesh.vertices[mesh.indices[i]];
    DrawPolygons(DrawMode::Triangles, expanded.data(), expanded.size());
  }

  void DrawArrays(DrawMode, size_t, size_t) {
    RG_LOGPOST_ERROR(Kernel::String("DirectX::DrawArrays: buffer API is the next stage; use DrawPolygons/DrawMesh").c_str());
  }
  void DrawElements(DrawMode, size_t) {
    RG_LOGPOST_ERROR(Kernel::String("DirectX::DrawElements: buffer API is the next stage; use DrawMesh").c_str());
  }

  void Clear(uint32_t bits, Kernel::vec4<float> color) {
    detail::State& s = detail::GetState();
    if (!s.init) return;
    s.clear_color = color;
    const float rgba[4] = { color.x, color.y, color.z, color.w };
    if (bits & static_cast<uint32_t>(ClearBits::Color))
      s.context->ClearRenderTargetView(s.rtv, rgba);
    if (bits & static_cast<uint32_t>(ClearBits::Depth))
      s.context->ClearDepthStencilView(s.dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
  }

  void SetViewport(int x, int y, uint32_t width, uint32_t height) {
    detail::State& s = detail::GetState();
    s.vp_x = x;
    s.vp_y = y;
    s.vp_w = width;
    s.vp_h = height;
    if (!s.init) return;
    D3D11_VIEWPORT vp{};
    vp.TopLeftX = static_cast<float>(x);
    vp.TopLeftY = static_cast<float>(y);
    vp.Width = static_cast<float>(width);
    vp.Height = static_cast<float>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    s.context->RSSetViewports(1, &vp);
  }

  void Present() {
    detail::State& s = detail::GetState();
    if (s.init) s.swapchain->Present(s.vsync ? 1 : 0, 0);
  }

  void SetVSync(bool on) { detail::GetState().vsync = on; }

  bool ReadPixels(int x, int y, uint32_t width, uint32_t height, BYTE* out_rgba) {
    using namespace detail;
    State& s = GetState();
    if (!s.init || !out_rgba || width == 0 || height == 0) return false;
    ID3D11Texture2D* backbuffer = nullptr;
    if (FAILED(s.swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D),
          reinterpret_cast<void**>(&backbuffer))))
      return false;
    D3D11_TEXTURE2D_DESC sd{};
    sd.Width = width;
    sd.Height = height;
    sd.MipLevels = 1;
    sd.ArraySize = 1;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.Usage = D3D11_USAGE_STAGING;
    sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* staging = nullptr;
    if (FAILED(s.device->CreateTexture2D(&sd, nullptr, &staging))) {
      backbuffer->Release();
      return false;
    }
    D3D11_BOX box{};
    box.left = static_cast<UINT>(x);
    box.top = static_cast<UINT>(y);
    box.right = static_cast<UINT>(x) + width;
    box.bottom = static_cast<UINT>(y) + height;
    box.front = 0;
    box.back = 1;
    s.context->CopySubresourceRegion(staging, 0, 0, 0, 0, backbuffer, 0, &box);
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(s.context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped))) {
      staging->Release();
      backbuffer->Release();
      return false;
    }
    for (uint32_t row = 0; row < height; ++row) {
      const BYTE* src = static_cast<const BYTE*>(mapped.pData) + row * mapped.RowPitch;
      BYTE* dst = out_rgba + static_cast<size_t>(row) * width * 4;
      for (uint32_t col = 0; col < width; ++col) {
        dst[col * 4] = src[col * 4 + 2];
        dst[col * 4 + 1] = src[col * 4 + 1];
        dst[col * 4 + 2] = src[col * 4];
        dst[col * 4 + 3] = src[col * 4 + 3];
      }
    }
    s.context->Unmap(staging, 0);
    staging->Release();
    backbuffer->Release();
    return true;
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

} // namespace Rinegine::Graphics::DirectX