#pragma once
/**
 * @file
 * @brief Renderer — средний уровень: владеет текущим бэкендом, кадрами и
 * runtime-переключением API (OpenGL↔Vulkan↔DirectX).
 *
 * Переключение (SwitchBackend) допускается ТОЛЬКО на границе кадра (между
 * EndFrame и BeginFrame): старый бэкенд выключается, новый инициализируется
 * с теми же BackendInitParams. GPU-ресурсы при этом теряются — объекты
 * высокого уровня пересоздают их через OnBackendChanged (Scene::SwitchBackend
 * делает это автоматически).
 *
 * Диспетчеризация: горячие пути (матрицы/отрисовка/кадр) — if-ветвление
 * DispatchIf, холодные (ресурсы) — таблица указателей BackendApi
 * (med/backend_dispatch.hpp). Выбор обоснован микробенчмарком
 * dispatch.benchmark: if не медленнее таблицы (числа — objects.html).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /**
   * @brief Среднеуровневый рендерер: текущий бэкенд + кадры + переключение.
   *
   * Некопируем; глобальный экземпляр — GetRenderer().
   */
  class Renderer {
  public:
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    ~Renderer() { Shutdown(); }

    /// Инициализировать выбранный бэкенд на нативном окне.
    bool Init(Api api, const BackendInitParams& params) {
      Shutdown();
      m_api = api;
      m_table = &GetBackendApi(api);
      m_params = params;
      if (!m_table->Init(params)) {
        RG_LOGPOST_WARN_SILENT((Kernel::String("Renderer::Init failed: ") + ApiName(api)).c_str());
        m_table = nullptr;
        return false;
      }
      m_init = true;
      RG_LOGPOST_INFO_SILENT((Kernel::String("Renderer: backend ") + ApiName(api)).c_str());
      return true;
    }

    /// Выключить текущий бэкенд (идемпотентно).
    void Shutdown() {
      if (m_init && m_table)
        m_table->Shutdown();
      m_init = false;
      m_frame = false;
      m_table = nullptr;
    }

    /**
     * @brief Переключить бэкенд в рантайме (только на границе кадра).
     * @return false если кадр открыт, тот же API уже активен или Init провален.
     */
    bool SwitchBackend(Api api) {
      if (m_frame) {
        RG_LOGPOST_WARN_SILENT("Renderer::SwitchBackend rejected: frame is open");
        return false;
      }
      if (m_init && api == m_api)
        return true;
      Api old = m_api;
      if (m_init && m_table)
        m_table->Shutdown();
      m_init = false;
      m_api = api;
      m_table = &GetBackendApi(api);
      if (!m_table->Init(m_params)) {
        RG_LOGPOST_WARN_SILENT((Kernel::String("Renderer::SwitchBackend Init failed: ") + ApiName(api)).c_str());
        m_table = nullptr;
        m_api = old;
        return false;
      }
      m_init = true;
      RG_LOGPOST_INFO_SILENT((Kernel::String("Renderer: switched to ") + ApiName(api)).c_str());
      return true;
    }

    Api CurrentApi() const { return m_api; }
    bool IsInit() const { return m_init; }
    bool FrameOpen() const { return m_frame; }
    const BackendApi& Table() const { return *m_table; }
    const BackendInitParams& Params() const { return m_params; }
    BackendInfo GetInfo() { return m_table ? m_table->GetInfo() : BackendInfo(); }

    /// Обновить размер поверхности (resize окна): GUI-матрицы и viewport.
    void SetSurfaceSize(uint32_t width, uint32_t height) {
      m_params.width = width;
      m_params.height = height;
      if (m_init)
        DispatchIf::SetViewport(m_api, 0, 0, width, height);
    }

    /// Открыть кадр (отрисовка между BeginFrame и EndFrame).
    bool BeginFrame() {
      if (!m_init || m_frame)
        return false;
      m_frame = true;
      return true;
    }
    /// Закрыть кадр и показать его (Present).
    void EndFrame() {
      if (!m_frame)
        return;
      DispatchIf::Present(m_api);
      m_frame = false;
    }

    // --- горячие пути: if-диспетчеризация (DispatchIf).
    // Микробенчмарк dispatch.benchmark: if не медленнее таблицы указателей
    // (прямые вызовы + предсказание переходов); числа — в objects.html.
    void Clear(uint32_t bits, Kernel::vec4<float> color) { DispatchIf::Clear(m_api, bits, color); }
    void SetViewport(int x, int y, uint32_t w, uint32_t h) { DispatchIf::SetViewport(m_api, x, y, w, h); }
    bool ReadPixels(int x, int y, uint32_t w, uint32_t h, BYTE* out) {
      return DispatchIf::ReadPixels(m_api, x, y, w, h, out);
    }

    void DrawMesh(const Mesh& mesh) { DispatchIf::DrawMesh(m_api, mesh); }
    void DrawPolygons(DrawMode mode, const Vertex* v, size_t n) { DispatchIf::DrawPolygons(m_api, mode, v, n); }
    void DrawArrays(DrawMode mode, size_t first, size_t count) { DispatchIf::DrawArrays(m_api, mode, first, count); }
    void DrawElements(DrawMode mode, size_t count) { DispatchIf::DrawElements(m_api, mode, count); }
    void DrawText(const Kernel::String& text, float x, float y, float scale, Kernel::vec4<float> color) {
      DispatchIf::DrawText(m_api, text, x, y, scale, color);
    }
    void BindTexture(TextureHandle t, int unit = 0) { DispatchIf::BindTexture(m_api, t, unit); }

    void SetMatrixMode(MatrixMode m) { DispatchIf::SetMatrixMode(m_api, m); }
    void LoadIdentity() { DispatchIf::LoadIdentity(m_api); }
    void LoadMatrixf(const mat4& m) { DispatchIf::LoadMatrixf(m_api, m); }
    mat4 GetMatrix(MatrixMode m) { return DispatchIf::GetMatrix(m_api, m); }
    void Translatef(float x, float y, float z) { DispatchIf::Translatef(m_api, x, y, z); }
    void Rotatef(float a, float x, float y, float z) { DispatchIf::Rotatef(m_api, a, x, y, z); }
    void Scalef(float x, float y, float z) { DispatchIf::Scalef(m_api, x, y, z); }
    void Ortho(float l, float r, float b, float t, float n, float f) { DispatchIf::Ortho(m_api, l, r, b, t, n, f); }
    void Frustum(float l, float r, float b, float t, float n, float f) { DispatchIf::Frustum(m_api, l, r, b, t, n, f); }
    void Perspective(float fovy, float aspect, float n, float f) { DispatchIf::Perspective(m_api, fovy, aspect, n, f); }

    // --- холодные пути (ресурсы): таблица указателей BackendApi ---
    void SetVSync(bool on) { m_table->SetVSync(on); }

    BufferHandle CreateBuffer(BufferTarget t) { return m_table->CreateBuffer(t); }
    void BufferData(BufferHandle b, const void* data, size_t bytes) { m_table->BufferData(b, data, bytes); }
    void BindBuffer(BufferHandle b) { m_table->BindBuffer(b); }
    void DestroyBuffer(BufferHandle b) { m_table->DestroyBuffer(b); }
    void SetVertexAttributes(BufferHandle b) { m_table->SetVertexAttributes(b); }

    TextureHandle CreateTexture(const TextureDesc& d) { return m_table->CreateTexture(d); }
    void TextureData(TextureHandle t, int x, int y, uint32_t w, uint32_t h, const BYTE* px) {
      m_table->TextureData(t, x, y, w, h, px);
    }
    void DestroyTexture(TextureHandle t) { m_table->DestroyTexture(t); }

    FontHandle LoadFont(const char* path, uint32_t px) { return m_table->LoadFont(path, px); }
    void DestroyFont(FontHandle f) { m_table->DestroyFont(f); }

    ShaderHandle CreateShader(const ShaderSource& s) { return m_table->CreateShader(s); }
    bool RecompileShader(ShaderHandle s, const ShaderSource& src) { return m_table->RecompileShader(s, src); }
    void UseShader(ShaderHandle s) { m_table->UseShader(s); }
    void DestroyShader(ShaderHandle s) { m_table->DestroyShader(s); }
    void SetUniformMat4(ShaderHandle s, const char* n, const mat4& m) { m_table->SetUniformMat4(s, n, m); }
    void SetUniformVec4(ShaderHandle s, const char* n, Kernel::vec4<float> v) { m_table->SetUniformVec4(s, n, v); }
    void SetUniformFloat(ShaderHandle s, const char* n, float v) { m_table->SetUniformFloat(s, n, v); }
    void SetUniformInt(ShaderHandle s, const char* n, int v) { m_table->SetUniformInt(s, n, v); }

  private:
    Api m_api = Api::OpenGL;
    const BackendApi* m_table = nullptr;
    BackendInitParams m_params;
    bool m_init = false;
    bool m_frame = false;
  };

  /// Глобальный рендерер (один на процесс; объекты высокого уровня берут его).
  inline Renderer& GetRenderer() {
    static Renderer r;
    return r;
  }

} // namespace Rinegine::Graphics