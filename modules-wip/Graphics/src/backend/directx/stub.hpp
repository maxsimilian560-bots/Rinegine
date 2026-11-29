#pragma once
/**
 * @file
 * @brief DirectX: заглушка для не-Windows платформ.
 *
 * Реальная реализация (D3D11) compile-тестируется MinGW; runtime-проверка
 * возможна только на Windows (или через DXVK — вне scope этапа 1).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics::DirectX {

  bool Init(const BackendInitParams&) {
    RG_LOGPOST_WARN(Kernel::String("DirectX backend requires Windows (D3D11); compile-tested via MinGW").c_str());
    return false;
  }
  void Shutdown() {}
  bool IsInit() { return false; }
  BackendInfo GetInfo() { return BackendInfo{}; }

  ShaderSource DefaultShaderSource() { return ShaderSource{}; }
  ShaderHandle CreateShader(const ShaderSource&) { return 0; }
  bool RecompileShader(ShaderHandle, const ShaderSource&) { return false; }
  void UseShader(ShaderHandle) {}
  void DestroyShader(ShaderHandle) {}
  void SetUniformMat4(ShaderHandle, const char*, const mat4&) {}
  void SetUniformVec4(ShaderHandle, const char*, Kernel::vec4<float>) {}
  void SetUniformFloat(ShaderHandle, const char*, float) {}
  void SetUniformInt(ShaderHandle, const char*, int) {}

  void DrawPolygons(DrawMode, const Vertex*, size_t) {}
  void DrawMesh(const Mesh&) {}
  void DrawArrays(DrawMode, size_t, size_t) {}
  void DrawElements(DrawMode, size_t) {}

  void Clear(uint32_t, Kernel::vec4<float>) {}
  void SetViewport(int, int, uint32_t, uint32_t) {}
  void Present() {}
  void SetVSync(bool) {}
  bool ReadPixels(int, int, uint32_t, uint32_t, BYTE*) { return false; }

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

} // namespace Rinegine::Graphics::DirectX