#pragma once
/**
 * @file
 * @brief OpenGL: заглушка для Win32 (WGL подключается на этапе платформы win32).
 *
 * Все функции универсального API присутствуют, Init возвращает false.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::OpenGL {

  bool Init(const BackendInitParams&) {
    RG_LOGPOST_WARN(Kernel::String("OpenGL backend on Win32: WGL path is the win32 platform stage").c_str());
    return false;
  }
  void Shutdown() {}
  bool IsInit() { return false; }
  BackendInfo GetInfo() { return BackendInfo{}; }

  BufferHandle CreateBuffer(BufferTarget) { return 0; }
  void BufferData(BufferHandle, const void*, size_t) {}
  void BindBuffer(BufferHandle) {}
  void DestroyBuffer(BufferHandle) {}

  ShaderSource DefaultShaderSource(uint32_t) { return ShaderSource{}; }
  ShaderHandle CreateShader(const ShaderSource&) { return 0; }
  bool RecompileShader(ShaderHandle, const ShaderSource&) { return false; }
  void UseShader(ShaderHandle) {}
  void DestroyShader(ShaderHandle) {}
  void SetUniformMat4(ShaderHandle, const char*, const mat4&) {}
  void SetUniformVec4(ShaderHandle, const char*, Kernel::vec4<float>) {}
  void SetUniformFloat(ShaderHandle, const char*, float) {}
  void SetUniformInt(ShaderHandle, const char*, int) {}

  TextureHandle CreateTexture(const TextureDesc&) { return 0; }
  void TextureData(TextureHandle, int, int, uint32_t, uint32_t, const BYTE*) {}
  void BindTexture(TextureHandle, int) {}
  void DestroyTexture(TextureHandle) {}

  FontHandle LoadFont(const char*, uint32_t) { return 0; }
  void DestroyFont(FontHandle) {}
  void DrawText(const Kernel::String&, float, float, float, Kernel::vec4<float>) {}

  void SetVertexAttributes(BufferHandle) {}
  void DrawArrays(DrawMode, size_t, size_t) {}
  void DrawElements(DrawMode, size_t) {}
  void DrawMesh(const Mesh&) {}
  void DrawPolygons(DrawMode, const Vertex*, size_t) {}

  void Clear(uint32_t, Kernel::vec4<float>) {}
  void SetViewport(int, int, uint32_t, uint32_t) {}
  void Present() {}
  bool ReadPixels(int, int, uint32_t, uint32_t, BYTE*) { return false; }
  void SetVSync(bool) {}

  void SetMatrixMode(MatrixMode) {}
  void LoadIdentity() {}
  void LoadMatrixf(const mat4&) {}
  mat4 GetMatrix(MatrixMode) { return mat4(); }
  void Translatef(float, float, float) {}
  void Rotatef(float, float, float, float) {}
  void Scalef(float, float, float) {}
  void Ortho(float, float, float, float, float, float) {}
  void Frustum(float, float, float, float, float, float) {}
  void Perspective(float, float, float, float) {}

  void VertexPointer(int, int, int, const void*) {}
  void ColorPointer(int, int, int, const void*) {}
  void TexCoordPointer(int, int, int, const void*) {}
  void EnableClientState(int) {}
  void DisableClientState(int) {}

} // namespace Rinegine::Graphics::OpenGL