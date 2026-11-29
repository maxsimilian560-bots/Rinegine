#pragma once
/**
 * @file
 * @brief Бэкенд DirectX: универсальный API (имена — по контракту backend/api.hpp).
 *
 * Этап 1: Direct3D 11, только Win32 (HWND в BackendInitParams::native_window).
 * Шейдеры — HLSL (ShaderSource: vertex/fragment = HLSL-исходники; входные
 * семантики POSITION/COLOR/TEXCOORD, cbuffer Frame register(b0):
 * viewProj/model/setTexture/ColorSet). На Linux — заглушка; реальная
 * реализация compile-тестируется MinGW, runtime-проверка — на Windows.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "dx.hpp"

namespace Rinegine::Graphics::DirectX {

  /// Лог-пост бэкенда (LogPost вместо старой Debug-отладки).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Создать D3D11 device/swapchain на HWND.
  bool Init(const BackendInitParams& params);
  /// Освободить ресурсы.
  void Shutdown();
  /// Инициализирован ли бэкенд.
  bool IsInit();
  /// Сведения о драйвере/версии.
  BackendInfo GetInfo();

  // --- шейдеры ---
  /// Встроенные исходники HLSL (vs_4_0/ps_4_0).
  ShaderSource DefaultShaderSource();
  /// Скомпилировать HLSL и создать шейдеры; 0 при ошибке.
  ShaderHandle CreateShader(const ShaderSource& src);
  /// Перекомпилировать на лету.
  bool RecompileShader(ShaderHandle sh, const ShaderSource& src);
  /// Сделать активным (0 = встроенный).
  void UseShader(ShaderHandle sh);
  /// Уничтожить.
  void DestroyShader(ShaderHandle sh);
  /// Матричные слоты (modelMat/viewMat/projMat); прочие имена — этап 2.
  void SetUniformMat4(ShaderHandle sh, const char* name, const mat4& m);
  /// См. SetUniformMat4.
  void SetUniformVec4(ShaderHandle sh, const char* name, Kernel::vec4<float> v);
  /// См. SetUniformMat4.
  void SetUniformFloat(ShaderHandle sh, const char* name, float v);
  /// setTexture/ColorSet; прочие имена — этап 2.
  void SetUniformInt(ShaderHandle sh, const char* name, int v);

  // --- отрисовка ---
  /// Отрисовка полигонов из клиентского массива вершин.
  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count);
  /// Отрисовка меша (индексы разворачиваются на CPU — этап 1).
  void DrawMesh(const Mesh& mesh);
  /// Буферный API — следующий этап.
  void DrawArrays(DrawMode mode, size_t first, size_t count);
  /// Буферный API — следующий этап.
  void DrawElements(DrawMode mode, size_t count);

  // --- состояние ---
  /// Очистить RTV/DSV.
  void Clear(uint32_t bits, Kernel::vec4<float> color);
  /// Viewport.
  void SetViewport(int x, int y, uint32_t width, uint32_t height);
  /// Показать кадр.
  void Present();
  /// VSync ( DXGI Present ).
  void SetVSync(bool on);
  /// Прочитать пиксели (RGBA8, origin сверху-слева).
  bool ReadPixels(int x, int y, uint32_t width, uint32_t height, BYTE* out_rgba);

  // --- матрицы (GL-конвенция, конверсия автоматическая) ---
  /// Выбрать слот.
  void SetMatrixMode(MatrixMode mode);
  /// Единичная в слот.
  void LoadIdentity();
  /// Загрузить в слот.
  void LoadMatrixf(const mat4& m);
  /// Прочитать слот.
  mat4 GetMatrix(MatrixMode mode);
  /// Перенос слота.
  void Translatef(float x, float y, float z);
  /// Поворот слота (градусы).
  void Rotatef(float angle_deg, float x, float y, float z);
  /// Масштаб слота.
  void Scalef(float x, float y, float z);
  /// Орто в слот.
  void Ortho(float left, float right, float bottom, float top, float znear, float zfar);
  /// Конус в слот.
  void Frustum(float left, float right, float bottom, float top, float znear, float zfar);
  /// Перспектива в слот (градусы).
  void Perspective(float fovy_deg, float aspect, float znear, float zfar);

} // namespace Rinegine::Graphics::DirectX