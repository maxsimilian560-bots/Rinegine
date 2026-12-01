#pragma once
/**
 * @file
 * @brief Диспетчеризация бэкендов рендера в рантайме (средний уровень).
 *
 * BackendApi — таблица указателей на функции универсального контракта
 * (backend/api.hpp); GetBackendApi(Api) отдаёт таблицу OpenGL/Vulkan/DirectX.
 * Renderer (med/renderer.hpp) вызывает текущую таблицу, поэтому переключение
 * API в рантайме — это подмена таблицы + переинициализация бэкенда.
 *
 * DispatchIf — альтернативная if-диспетчеризация тех же горячих функций;
 * используется микробенчмарком (сюит dispatch) для выбора механизма.
 *
 * DirectX этап 1 не реализует буферы/текстуры/шрифты — соответствующие
 * ячейки таблицы заполнены безопасными заглушками (detail::Dx*).
 *
 * Зависимости: backend/set.hpp должен быть подключён раньше (цепочка модуля).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// Лог-пост средне/высокого уровня (один на пространство Graphics).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Идентификатор бэкенда рендера.
  enum class Api {
    OpenGL,   ///< OpenGL 2.0/3.3/4.6 (GLX/WGL) или ES3 (EGL, Android)
    Vulkan,   ///< Vulkan 1.x (Xlib/Win32/Android surface)
    DirectX   ///< Direct3D 11 (Win32; на Linux/Android — заглушка)
  };

  /// Имя бэкенда ("OpenGL"/"Vulkan"/"DirectX").
  inline const char* ApiName(Api api) {
    switch (api) {
      case Api::OpenGL: return "OpenGL";
      case Api::Vulkan: return "Vulkan";
      case Api::DirectX: return "DirectX";
    }
    return "?";
  }

  namespace detail {
    // Заглушки DirectX для функций вне контракта этапа 1 (буферы/текстуры/
    // шрифты). Молчаливые: поведение документировано в backend-api.html.
    inline BufferHandle DxCreateBuffer(BufferTarget) { return 0; }
    inline void DxBufferData(BufferHandle, const void*, size_t) {}
    inline void DxBindBuffer(BufferHandle) {}
    inline void DxDestroyBuffer(BufferHandle) {}
    inline void DxSetVertexAttributes(BufferHandle) {}
    inline TextureHandle DxCreateTexture(const TextureDesc&) { return 0; }
    inline void DxTextureData(TextureHandle, int, int, uint32_t, uint32_t, const BYTE*) {}
    inline void DxBindTexture(TextureHandle, int) {}
    inline void DxDestroyTexture(TextureHandle) {}
    inline FontHandle DxLoadFont(const char*, uint32_t) { return 0; }
    inline void DxDestroyFont(FontHandle) {}
    inline void DxDrawText(const Kernel::String&, float, float, float, Kernel::vec4<float>) {}
  } // namespace detail

  /**
   * @brief Таблица указателей на функции универсального контракта.
   *
   * Сигнатуры один-в-один с backend/api.hpp; BindTexture без значения по
   * умолчанию (unit передаётся явно).
   */
  struct BackendApi {
    bool (*Init)(const BackendInitParams&);
    void (*Shutdown)();
    bool (*IsInit)();
    BackendInfo (*GetInfo)();

    BufferHandle (*CreateBuffer)(BufferTarget);
    void (*BufferData)(BufferHandle, const void*, size_t);
    void (*BindBuffer)(BufferHandle);
    void (*DestroyBuffer)(BufferHandle);
    void (*SetVertexAttributes)(BufferHandle);

    ShaderHandle (*CreateShader)(const ShaderSource&);
    bool (*RecompileShader)(ShaderHandle, const ShaderSource&);
    void (*UseShader)(ShaderHandle);
    void (*DestroyShader)(ShaderHandle);
    void (*SetUniformMat4)(ShaderHandle, const char*, const mat4&);
    void (*SetUniformVec4)(ShaderHandle, const char*, Kernel::vec4<float>);
    void (*SetUniformFloat)(ShaderHandle, const char*, float);
    void (*SetUniformInt)(ShaderHandle, const char*, int);

    TextureHandle (*CreateTexture)(const TextureDesc&);
    void (*TextureData)(TextureHandle, int, int, uint32_t, uint32_t, const BYTE*);
    void (*BindTexture)(TextureHandle, int);
    void (*DestroyTexture)(TextureHandle);

    FontHandle (*LoadFont)(const char*, uint32_t);
    void (*DestroyFont)(FontHandle);
    void (*DrawText)(const Kernel::String&, float, float, float, Kernel::vec4<float>);

    void (*DrawArrays)(DrawMode, size_t, size_t);
    void (*DrawElements)(DrawMode, size_t);
    void (*DrawMesh)(const Mesh&);
    void (*DrawPolygons)(DrawMode, const Vertex*, size_t);

    void (*Clear)(uint32_t, Kernel::vec4<float>);
    void (*SetViewport)(int, int, uint32_t, uint32_t);
    void (*Present)();
    void (*SetVSync)(bool);
    bool (*ReadPixels)(int, int, uint32_t, uint32_t, BYTE*);

    void (*SetMatrixMode)(MatrixMode);
    void (*LoadIdentity)();
    void (*LoadMatrixf)(const mat4&);
    mat4 (*GetMatrix)(MatrixMode);
    void (*Translatef)(float, float, float);
    void (*Rotatef)(float, float, float, float);
    void (*Scalef)(float, float, float);
    void (*Ortho)(float, float, float, float, float, float);
    void (*Frustum)(float, float, float, float, float, float);
    void (*Perspective)(float, float, float, float);
  };

  /// Таблица бэкенда OpenGL.
  inline const BackendApi& OpenGlApi() {
    static const BackendApi t = {
      &OpenGL::Init, &OpenGL::Shutdown, &OpenGL::IsInit, &OpenGL::GetInfo,
      &OpenGL::CreateBuffer, &OpenGL::BufferData, &OpenGL::BindBuffer,
      &OpenGL::DestroyBuffer, &OpenGL::SetVertexAttributes,
      &OpenGL::CreateShader, &OpenGL::RecompileShader, &OpenGL::UseShader,
      &OpenGL::DestroyShader, &OpenGL::SetUniformMat4, &OpenGL::SetUniformVec4,
      &OpenGL::SetUniformFloat, &OpenGL::SetUniformInt,
      &OpenGL::CreateTexture, &OpenGL::TextureData, &OpenGL::BindTexture,
      &OpenGL::DestroyTexture,
      &OpenGL::LoadFont, &OpenGL::DestroyFont, &OpenGL::DrawText,
      &OpenGL::DrawArrays, &OpenGL::DrawElements, &OpenGL::DrawMesh,
      &OpenGL::DrawPolygons,
      &OpenGL::Clear, &OpenGL::SetViewport, &OpenGL::Present, &OpenGL::SetVSync,
      &OpenGL::ReadPixels,
      &OpenGL::SetMatrixMode, &OpenGL::LoadIdentity, &OpenGL::LoadMatrixf,
      &OpenGL::GetMatrix, &OpenGL::Translatef, &OpenGL::Rotatef, &OpenGL::Scalef,
      &OpenGL::Ortho, &OpenGL::Frustum, &OpenGL::Perspective
    };
    return t;
  }

  /// Таблица бэкенда Vulkan.
  inline const BackendApi& VulkanApi() {
    static const BackendApi t = {
      &Vulkan::Init, &Vulkan::Shutdown, &Vulkan::IsInit, &Vulkan::GetInfo,
      &Vulkan::CreateBuffer, &Vulkan::BufferData, &Vulkan::BindBuffer,
      &Vulkan::DestroyBuffer, &Vulkan::SetVertexAttributes,
      &Vulkan::CreateShader, &Vulkan::RecompileShader, &Vulkan::UseShader,
      &Vulkan::DestroyShader, &Vulkan::SetUniformMat4, &Vulkan::SetUniformVec4,
      &Vulkan::SetUniformFloat, &Vulkan::SetUniformInt,
      &Vulkan::CreateTexture, &Vulkan::TextureData, &Vulkan::BindTexture,
      &Vulkan::DestroyTexture,
      &Vulkan::LoadFont, &Vulkan::DestroyFont, &Vulkan::DrawText,
      &Vulkan::DrawArrays, &Vulkan::DrawElements, &Vulkan::DrawMesh,
      &Vulkan::DrawPolygons,
      &Vulkan::Clear, &Vulkan::SetViewport, &Vulkan::Present, &Vulkan::SetVSync,
      &Vulkan::ReadPixels,
      &Vulkan::SetMatrixMode, &Vulkan::LoadIdentity, &Vulkan::LoadMatrixf,
      &Vulkan::GetMatrix, &Vulkan::Translatef, &Vulkan::Rotatef, &Vulkan::Scalef,
      &Vulkan::Ortho, &Vulkan::Frustum, &Vulkan::Perspective
    };
    return t;
  }

  /// Таблица бэкенда DirectX (этап 1: буферы/текстуры/шрифты — заглушки).
  inline const BackendApi& DirectXApi() {
    static const BackendApi t = {
      &DirectX::Init, &DirectX::Shutdown, &DirectX::IsInit, &DirectX::GetInfo,
      &detail::DxCreateBuffer, &detail::DxBufferData, &detail::DxBindBuffer,
      &detail::DxDestroyBuffer, &detail::DxSetVertexAttributes,
      &DirectX::CreateShader, &DirectX::RecompileShader, &DirectX::UseShader,
      &DirectX::DestroyShader, &DirectX::SetUniformMat4, &DirectX::SetUniformVec4,
      &DirectX::SetUniformFloat, &DirectX::SetUniformInt,
      &detail::DxCreateTexture, &detail::DxTextureData, &detail::DxBindTexture,
      &detail::DxDestroyTexture,
      &detail::DxLoadFont, &detail::DxDestroyFont, &detail::DxDrawText,
      &DirectX::DrawArrays, &DirectX::DrawElements, &DirectX::DrawMesh,
      &DirectX::DrawPolygons,
      &DirectX::Clear, &DirectX::SetViewport, &DirectX::Present, &DirectX::SetVSync,
      &DirectX::ReadPixels,
      &DirectX::SetMatrixMode, &DirectX::LoadIdentity, &DirectX::LoadMatrixf,
      &DirectX::GetMatrix, &DirectX::Translatef, &DirectX::Rotatef, &DirectX::Scalef,
      &DirectX::Ortho, &DirectX::Frustum, &DirectX::Perspective
    };
    return t;
  }

  /// Таблица указателей на функции выбранного бэкенда.
  inline const BackendApi& GetBackendApi(Api api) {
    switch (api) {
      case Api::OpenGL: return OpenGlApi();
      case Api::Vulkan: return VulkanApi();
      case Api::DirectX: return DirectXApi();
    }
    return OpenGlApi();
  }

  /**
   * @brief If-диспетчеризация горячих функций (альтернатива таблице).
   *
   * Прямые вызовы через ветвление по Api; компилятор может инлайнить и
   * предсказывать переходы. Используется микробенчмарком dispatch.benchmark
   * для сравнения с таблицей указателей; победитель применяется в Renderer.
   */
  namespace DispatchIf {
    inline void SetMatrixMode(Api api, MatrixMode mode) {
      if (api == Api::OpenGL) OpenGL::SetMatrixMode(mode);
      else if (api == Api::Vulkan) Vulkan::SetMatrixMode(mode);
      else DirectX::SetMatrixMode(mode);
    }
    inline void LoadIdentity(Api api) {
      if (api == Api::OpenGL) OpenGL::LoadIdentity();
      else if (api == Api::Vulkan) Vulkan::LoadIdentity();
      else DirectX::LoadIdentity();
    }
    inline void Translatef(Api api, float x, float y, float z) {
      if (api == Api::OpenGL) OpenGL::Translatef(x, y, z);
      else if (api == Api::Vulkan) Vulkan::Translatef(x, y, z);
      else DirectX::Translatef(x, y, z);
    }
    inline void Rotatef(Api api, float a, float x, float y, float z) {
      if (api == Api::OpenGL) OpenGL::Rotatef(a, x, y, z);
      else if (api == Api::Vulkan) Vulkan::Rotatef(a, x, y, z);
      else DirectX::Rotatef(a, x, y, z);
    }
    inline void Clear(Api api, uint32_t bits, Kernel::vec4<float> color) {
      if (api == Api::OpenGL) OpenGL::Clear(bits, color);
      else if (api == Api::Vulkan) Vulkan::Clear(bits, color);
      else DirectX::Clear(bits, color);
    }
    inline void DrawPolygons(Api api, DrawMode mode, const Vertex* v, size_t n) {
      if (api == Api::OpenGL) OpenGL::DrawPolygons(mode, v, n);
      else if (api == Api::Vulkan) Vulkan::DrawPolygons(mode, v, n);
      else DirectX::DrawPolygons(mode, v, n);
    }
    inline void Present(Api api) {
      if (api == Api::OpenGL) OpenGL::Present();
      else if (api == Api::Vulkan) Vulkan::Present();
      else DirectX::Present();
    }
    inline bool ReadPixels(Api api, int x, int y, uint32_t w, uint32_t h, BYTE* out) {
      if (api == Api::OpenGL) return OpenGL::ReadPixels(x, y, w, h, out);
      if (api == Api::Vulkan) return Vulkan::ReadPixels(x, y, w, h, out);
      return DirectX::ReadPixels(x, y, w, h, out);
    }
    inline void Scalef(Api api, float x, float y, float z) {
      if (api == Api::OpenGL) OpenGL::Scalef(x, y, z);
      else if (api == Api::Vulkan) Vulkan::Scalef(x, y, z);
      else DirectX::Scalef(x, y, z);
    }
    inline void LoadMatrixf(Api api, const mat4& m) {
      if (api == Api::OpenGL) OpenGL::LoadMatrixf(m);
      else if (api == Api::Vulkan) Vulkan::LoadMatrixf(m);
      else DirectX::LoadMatrixf(m);
    }
    inline mat4 GetMatrix(Api api, MatrixMode mode) {
      if (api == Api::OpenGL) return OpenGL::GetMatrix(mode);
      if (api == Api::Vulkan) return Vulkan::GetMatrix(mode);
      return DirectX::GetMatrix(mode);
    }
    inline void Ortho(Api api, float l, float r, float b, float t, float n, float f) {
      if (api == Api::OpenGL) OpenGL::Ortho(l, r, b, t, n, f);
      else if (api == Api::Vulkan) Vulkan::Ortho(l, r, b, t, n, f);
      else DirectX::Ortho(l, r, b, t, n, f);
    }
    inline void Frustum(Api api, float l, float r, float b, float t, float n, float f) {
      if (api == Api::OpenGL) OpenGL::Frustum(l, r, b, t, n, f);
      else if (api == Api::Vulkan) Vulkan::Frustum(l, r, b, t, n, f);
      else DirectX::Frustum(l, r, b, t, n, f);
    }
    inline void Perspective(Api api, float fovy, float aspect, float n, float f) {
      if (api == Api::OpenGL) OpenGL::Perspective(fovy, aspect, n, f);
      else if (api == Api::Vulkan) Vulkan::Perspective(fovy, aspect, n, f);
      else DirectX::Perspective(fovy, aspect, n, f);
    }
    inline void DrawMesh(Api api, const Mesh& mesh) {
      if (api == Api::OpenGL) OpenGL::DrawMesh(mesh);
      else if (api == Api::Vulkan) Vulkan::DrawMesh(mesh);
      else DirectX::DrawMesh(mesh);
    }
    inline void DrawArrays(Api api, DrawMode mode, size_t first, size_t count) {
      if (api == Api::OpenGL) OpenGL::DrawArrays(mode, first, count);
      else if (api == Api::Vulkan) Vulkan::DrawArrays(mode, first, count);
      else DirectX::DrawArrays(mode, first, count);
    }
    inline void DrawElements(Api api, DrawMode mode, size_t count) {
      if (api == Api::OpenGL) OpenGL::DrawElements(mode, count);
      else if (api == Api::Vulkan) Vulkan::DrawElements(mode, count);
      else DirectX::DrawElements(mode, count);
    }
    inline void DrawText(Api api, const Kernel::String& text, float x, float y, float scale, Kernel::vec4<float> color) {
      if (api == Api::OpenGL) OpenGL::DrawText(text, x, y, scale, color);
      else if (api == Api::Vulkan) Vulkan::DrawText(text, x, y, scale, color);
      else detail::DxDrawText(text, x, y, scale, color); // DirectX этап 1: заглушка
    }
    inline void BindTexture(Api api, TextureHandle tex, int unit) {
      if (api == Api::OpenGL) OpenGL::BindTexture(tex, unit);
      else if (api == Api::Vulkan) Vulkan::BindTexture(tex, unit);
      else detail::DxBindTexture(tex, unit); // DirectX этап 1: заглушка
    }
    inline void SetViewport(Api api, int x, int y, uint32_t w, uint32_t h) {
      if (api == Api::OpenGL) OpenGL::SetViewport(x, y, w, h);
      else if (api == Api::Vulkan) Vulkan::SetViewport(x, y, w, h);
      else DirectX::SetViewport(x, y, w, h);
    }
  } // namespace DispatchIf

} // namespace Rinegine::Graphics