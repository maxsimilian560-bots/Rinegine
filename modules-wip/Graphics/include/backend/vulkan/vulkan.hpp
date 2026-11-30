#pragma once
/**
 * @file
 * @brief Бэкенд Vulkan: универсальный API (имена — по контракту backend/api.hpp).
 *
 * Этап 1: контекст (Xlib surface), swapchain, render pass, пайплайны,
 * шейдеры (GLSL → SPIR-V через libshaderc), матричные слоты, отрисовка
 * полигонов/мешей, Clear/SetViewport/Present/SetVSync, ReadPixels.
 * Текстуры и текст — следующий этап (универсальные имена зарезервированы).
 *
 * Матрицы принимаются в GL-конвенции и приводятся к Vulkan автоматически
 * (Y-flip + z ∈ [0,1]). Шейдеры пишутся на GLSL 450 с UBO
 * (set=0, binding=0: viewProj/model/setTexture/ColorSet); атрибуты
 * location 0/1/2 = rg_Vertex/rg_Color/rg_TextureCoord (как в OpenGL).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "vk.hpp"

namespace Rinegine::Graphics::Vulkan {

  /// Лог-пост бэкенда (LogPost вместо старой Debug-отладки).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Создать instance/device/swapchain на нативном окне X11.
  bool Init(const BackendInitParams& params);
  /// Освободить все ресурсы Vulkan.
  void Shutdown();
  /// Инициализирован ли бэкенд.
  bool IsInit();
  /// Сведения о драйвере/версии.
  BackendInfo GetInfo();

  // --- шейдеры ---
  /// Встроенные исходники (GLSL 450, UBO viewProj/model).
  ShaderSource DefaultShaderSource();
  /// Скомпилировать GLSL → SPIR-V и создать пайплайн; 0 при ошибке.
  ShaderHandle CreateShader(const ShaderSource& src);
  /// Перекомпилировать программу на лету.
  bool RecompileShader(ShaderHandle sh, const ShaderSource& src);
  /// Сделать программу активной (0 = встроенная).
  void UseShader(ShaderHandle sh);
  /// Уничтожить программу.
  void DestroyShader(ShaderHandle sh);
  /// Uniform'ы пишутся в UBO кадра; произвольные имена пока не поддержаны
  /// (этап 1: только матричные слоты). Возвращают false, если имя неизвестно.
  void SetUniformMat4(ShaderHandle sh, const char* name, const mat4& m);
  /// См. SetUniformMat4.
  void SetUniformVec4(ShaderHandle sh, const char* name, Kernel::vec4<float> v);
  /// См. SetUniformMat4.
  void SetUniformFloat(ShaderHandle sh, const char* name, float v);
  /// См. SetUniformMat4.
  void SetUniformInt(ShaderHandle sh, const char* name, int v);

  // --- буферы ---
  /// Создать host-visible буфер заданного назначения.
  BufferHandle CreateBuffer(BufferTarget target);
  /// Загрузить данные (memcpy в отображённую память, с ростом).
  void BufferData(BufferHandle buf, const void* data, size_t bytes);
  /// Привязать буфер (вершинный — к vertex input, индексный — к index buffer).
  void BindBuffer(BufferHandle buf);
  /// Уничтожить буфер.
  void DestroyBuffer(BufferHandle buf);
  /// Привязать вершинный буфер (layout фиксирован в пайплайне: Vertex).
  void SetVertexAttributes(BufferHandle buf);

  // --- текстуры ---
  /// Создать текстуру (linear-tiling host-visible образ + сэмплер + set).
  TextureHandle CreateTexture(const TextureDesc& desc);
  /// Обновить область текстуры.
  void TextureData(TextureHandle tex, int x, int y, uint32_t width, uint32_t height, const BYTE* pixels);
  /// Привязать текстуру (descriptor set); включает сэмплирование (setTexture).
  void BindTexture(TextureHandle tex, int unit = 0);
  /// Уничтожить текстуру.
  void DestroyTexture(TextureHandle tex);

  // --- текст (FreeType) ---
  /// Загрузить TTF/OTF, растр глифов в атлас R8 по требованию.
  FontHandle LoadFont(const char* path, uint32_t pixel_height);
  /// Освободить шрифт и атлас.
  void DestroyFont(FontHandle font);
  /// Отрисовка текста (базовая линия слева, scale, color); UTF-8 ядра.
  void DrawText(const Kernel::String& text, float x, float y, float scale, Kernel::vec4<float> color);

  // --- отрисовка ---
  /// Отрисовка полигонов из клиентского массива вершин.
  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count);
  /// Отрисовка меша (вершины + индексы через индексный буфер).
  void DrawMesh(const Mesh& mesh);
  /// Отрисовка из привязанного вершинного буфера.
  void DrawArrays(DrawMode mode, size_t first, size_t count);
  /// Отрисовка по индексам из привязанного индексного буфера (uint32).
  void DrawElements(DrawMode mode, size_t count);

  // --- состояние ---
  /// Очистить буферы (в начале кадра или vkCmdClearAttachments внутри кадра).
  void Clear(uint32_t bits, Kernel::vec4<float> color);
  /// Установить viewport (динамическое состояние).
  void SetViewport(int x, int y, uint32_t width, uint32_t height);
  /// Завершить кадр и показать (submit + present).
  void Present();
  /// Вертикальная синхронизация (FIFO vs IMMEDIATE; пересоздаёт swapchain).
  void SetVSync(bool on);
  /// Прочитать пиксели кадра (RGBA8); завершает текущий кадр.
  bool ReadPixels(int x, int y, uint32_t width, uint32_t height, BYTE* out_rgba);

  // --- матрицы преобразования (GL-конвенция, конверсия автоматическая) ---
  /// Выбрать активный слот матрицы.
  void SetMatrixMode(MatrixMode mode);
  /// Единичная матрица в активный слот.
  void LoadIdentity();
  /// Загрузить матрицу в активный слот.
  void LoadMatrixf(const mat4& m);
  /// Прочитать матрицу слота.
  mat4 GetMatrix(MatrixMode mode);
  /// Перенос активного слота.
  void Translatef(float x, float y, float z);
  /// Поворот активного слота (градусы).
  void Rotatef(float angle_deg, float x, float y, float z);
  /// Масштаб активного слота.
  void Scalef(float x, float y, float z);
  /// Ортографическая проекция в активный слот.
  void Ortho(float left, float right, float bottom, float top, float znear, float zfar);
  /// Усечённый конус в активный слот.
  void Frustum(float left, float right, float bottom, float top, float znear, float zfar);
  /// Перспектива в активный слот (градусы).
  void Perspective(float fovy_deg, float aspect, float znear, float zfar);

} // namespace Rinegine::Graphics::Vulkan