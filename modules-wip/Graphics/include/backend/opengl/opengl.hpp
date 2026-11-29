#pragma once
/**
 * @file
 * @brief Бэкенд OpenGL: универсальный API (имена — по контракту backend/api.hpp).
 *
 * Профили: OpenGL 2.0 (compat, fixed-function + шейдеры), 3.3 core, 4.6 core.
 * Версия выбирается BackendInitParams::gl_version (200/330/460, 0 = авто:
 * пробуется 4.6 → 3.3 → 2.0). Контекст создаётся через GLX на нативном
 * окне X11 (этап платформы x11); Win32/WGL — этап win32.
 *
 * Матрицы: три слота (model/view/projection) хранятся как статические mat4.
 * В профиле 2.0 слоты синхронизируются с fixed-function стеком GL; в 3.3+
 * загружаются в uniform'ы активного шейдера при отрисовке.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "gl.hpp"

namespace Rinegine::Graphics::OpenGL {

  /// Лог-пост бэкенда (LogPost вместо старой Debug-отладки).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Создать контекст на нативном окне и инициализировать бэкенд.
  bool Init(const BackendInitParams& params);
  /// Освободить все ресурсы и контекст.
  void Shutdown();
  /// Инициализирован ли бэкенд.
  bool IsInit();
  /// Сведения о драйвере/версии.
  BackendInfo GetInfo();

#ifndef RG_OPENGL_UNAVAILABLE
  /// Выбрать XVisualInfo для окна (окно должно быть создано с этим визуалом).
  /// Вызывается ДО Init платформой/тестом; nullptr при ошибке.
  XVisualInfo* ChooseVisual(void* native_display, int msaa);
#endif

  // --- буферы ---
  /// Создать пустой буфер заданного назначения.
  BufferHandle CreateBuffer(BufferTarget target);
  /// Загрузить данные в буфер (usage: static/dynamic подсказка драйверу).
  void BufferData(BufferHandle buf, const void* data, size_t bytes);
  /// Привязать буфер к своей цели.
  void BindBuffer(BufferHandle buf);
  /// Уничтожить буфер.
  void DestroyBuffer(BufferHandle buf);

  // --- шейдеры ---
  /// Встроенные исходники шейдеров по профилю (200→GLSL 120, 330/460→core).
  ShaderSource DefaultShaderSource(uint32_t version);
  /// Скомпилировать и слинковать программу; 0 при ошибке (лог в Debug).
  ShaderHandle CreateShader(const ShaderSource& src);
  /// Перекомпилировать программу на лету (для разных объектов).
  bool RecompileShader(ShaderHandle sh, const ShaderSource& src);
  /// Сделать программу активной (0 = встроенная по умолчанию).
  void UseShader(ShaderHandle sh);
  /// Уничтожить программу.
  void DestroyShader(ShaderHandle sh);
  /// Uniform mat4 по имени.
  void SetUniformMat4(ShaderHandle sh, const char* name, const mat4& m);
  /// Uniform vec4 по имени.
  void SetUniformVec4(ShaderHandle sh, const char* name, Kernel::vec4<float> v);
  /// Uniform float по имени.
  void SetUniformFloat(ShaderHandle sh, const char* name, float v);
  /// Uniform int по имени.
  void SetUniformInt(ShaderHandle sh, const char* name, int v);

  // --- текстуры ---
  /// Создать текстуру по описанию (данные загружаются сразу, если pixels != null).
  TextureHandle CreateTexture(const TextureDesc& desc);
  /// Обновить область текстуры (x/y — левый нижний угол в GL-конвенции).
  void TextureData(TextureHandle tex, int x, int y, uint32_t width, uint32_t height, const BYTE* pixels);
  /// Привязать текстуру к текстурному юниту; включает сэмплирование во
  /// встроенном шейдере (uniform setTexture) и задаёт sampler tex_2d.
  void BindTexture(TextureHandle tex, int unit = 0);
  /// Уничтожить текстуру.
  void DestroyTexture(TextureHandle tex);

  // --- текст (FreeType) ---
  /// Загрузить TTF/OTF шрифт, растеризовать глифы в атлас по требованию.
  FontHandle LoadFont(const char* path, uint32_t pixel_height);
  /// Освободить шрифт и его атлас.
  void DestroyFont(FontHandle font);
  /// Отрисовка текста: (x,y) — базовая линия левого края, scale — множитель
  /// кегля, color — цвет. Работает в текущей проекции (для пиксельных
  /// координат настрой Ortho). UTF-8 декодируется конвертером ядра.
  void DrawText(const Kernel::String& text, float x, float y, float scale, Kernel::vec4<float> color);

  // --- отрисовка ---
  /// Настроить стандартный Vertex-layout на вершинном буфере (3.3+).
  void SetVertexAttributes(BufferHandle buf);
  /// Отрисовка примитивов из массива вершин (без индексов).
  void DrawArrays(DrawMode mode, size_t first, size_t count);
  /// Отрисовка по индексам (uint32) из привязанного Index-буфера.
  void DrawElements(DrawMode mode, size_t count);
  /// Отрисовка меша (вершины + опциональные индексы).
  void DrawMesh(const Mesh& mesh);
  /// Отрисовка полигонов из клиентского массива вершин (удобный вход).
  void DrawPolygons(DrawMode mode, const Vertex* vertices, size_t count);

  // --- состояние ---
  /// Очистить буферы (биты ClearBits) заданным цветом.
  void Clear(uint32_t bits, Kernel::vec4<float> color);
  /// Установить viewport.
  void SetViewport(int x, int y, uint32_t width, uint32_t height);
  /// Показать кадр (swap buffers).
  void Present();
  /// Прочитать пиксели кадра (RGBA8, origin слева снизу).
  bool ReadPixels(int x, int y, uint32_t width, uint32_t height, BYTE* out_rgba);
  /// Вертикальная синхронизация.
  void SetVSync(bool on);

  // --- матрицы преобразования ---
  /// Выбрать активный слот матрицы.
  void SetMatrixMode(MatrixMode mode);
  /// Единичная матрица в активный слот.
  void LoadIdentity();
  /// Загрузить матрицу в активный слот.
  void LoadMatrixf(const mat4& m);
  /// Прочитать матрицу слота.
  mat4 GetMatrix(MatrixMode mode);
  /// Перенос активного слота (градусы не используются; x/y/z — единицы мира).
  void Translatef(float x, float y, float z);
  /// Поворот активного слота: угол в ГРАДУСАХ вокруг оси (x,y,z).
  void Rotatef(float angle_deg, float x, float y, float z);
  /// Масштаб активного слота.
  void Scalef(float x, float y, float z);
  /// Ортографическая проекция в активный слот (заменяет слот).
  void Ortho(float left, float right, float bottom, float top, float znear, float zfar);
  /// Усечённый конус в активный слот (заменяет слот).
  void Frustum(float left, float right, float bottom, float top, float znear, float zfar);
  /// Перспектива в активный слот: угол в ГРАДУСАХ (заменяет слот).
  void Perspective(float fovy_deg, float aspect, float znear, float zfar);

  // --- legacy-совместимость (профиль 2.0, имена из старого API) ---
  /// Указатель клиентского массива вершин (glVertexPointer).
  void VertexPointer(int size, int type, int stride, const void* pointer);
  /// Указатель клиентского массива цветов (glColorPointer).
  void ColorPointer(int size, int type, int stride, const void* pointer);
  /// Указатель клиентского массива uv (glTexCoordPointer).
  void TexCoordPointer(int size, int type, int stride, const void* pointer);
  /// Включить клиентский массив (0=вершины,1=цвета,2=uv — ATTRIB порядок).
  void EnableClientState(int array);
  /// Выключить клиентский массив.
  void DisableClientState(int array);

#ifndef RG_OPENGL_UNAVAILABLE
  namespace detail {
    /// Запись шейдерной программы.
    struct ShaderRecord {
      GLuint prog = 0;          ///< GL-программа (0 = запись свободна)
      int loc_proj = -1;        ///< кэш uniform projMat
      int loc_view = -1;        ///< кэш uniform viewMat
      int loc_model = -1;       ///< кэш uniform modelMat
    };
    /// Запись буфера.
    struct BufferRecord {
      GLuint id = 0;                 ///< GL-буфер (0 = запись свободна)
      BufferTarget target = BufferTarget::Vertex; ///< назначение
      size_t bytes = 0;              ///< размер данных
    };
    /// Запись текстуры.
    struct TextureRecord {
      GLuint id = 0;                 ///< GL-текстура (0 = запись свободна)
      uint32_t width = 0, height = 0;///< размер
      TextureFormat format = TextureFormat::RGBA8; ///< формат пикселей
    };
    /// Растеризованный глиф в атласе шрифта.
    struct GlyphRecord {
      uint32_t cp = 0;               ///< кодпоинт
      float u0 = 0, v0 = 0, u1 = 0, v1 = 0; ///< uv в атласе (v0 = верх глифа)
      int width = 0, height = 0;     ///< размер растра
      int bearing_x = 0, bearing_y = 0; ///< смещения от базовой линии
      float advance = 0;             ///< шаг по X
    };
    /// Запись шрифта (FreeType + атлас).
    struct FontRecord {
      FT_Face face = nullptr;        ///< FreeType face (null = запись свободна)
      TextureHandle atlas = 0;       ///< текстура-атлас R8
      uint32_t pixel_height = 0;     ///< кегль
      Kernel::Array<GlyphRecord> glyphs; ///< кэш глифов (линейный поиск)
      int pen_x = 0, pen_y = 0, row_h = 0; ///< упаковка атласа (полки)
    };
    /// Внутреннее состояние бэкенда (одна штука на процесс).
    struct State {
      bool init = false;             ///< Init прошёл успешно
      Display* display = nullptr;    ///< X11 display
      Window window = 0;             ///< X11 window
      GLXContext context = nullptr;  ///< GLX-контекст
      uint32_t version = 0;          ///< 200/330/460
      bool core = false;             ///< core profile (3.3+)
      BackendInfo info;              ///< сведения о драйвере
      uint32_t width = 0, height = 0;///< размер поверхности
      bool vsync = true;             ///< текущий vsync

      mat4 model;                    ///< модельная матрица
      mat4 view;                     ///< видовая матрица
      mat4 projection;               ///< проекционная матрица
      MatrixMode matrix_mode = MatrixMode::Projection; ///< активный слот

      Kernel::Array<ShaderRecord> shaders; ///< хэндл = индекс+1
      Kernel::Array<BufferRecord> buffers; ///< хэндл = индекс+1
      Kernel::Array<TextureRecord> textures; ///< хэндл = индекс+1
      Kernel::Array<FontRecord> fonts;   ///< хэндл = индекс+1
      FT_Library ft = nullptr;           ///< FreeType (ленивая инициализация)
      ShaderHandle text_shader = 0;      ///< встроенный шейдер текста
      ShaderHandle current_shader = 0;     ///< активная программа
      ShaderHandle default_shader = 0;     ///< встроенная программа

      GLuint scratch_vao = 0;        ///< VAO для DrawPolygons/DrawMesh (3.3+)
      GLuint scratch_vbo = 0;        ///< VBO для клиентских вершин
      GLuint scratch_ebo = 0;        ///< EBO для индексов меша
    };
    /// Доступ к состоянию.
    State& GetState();
    /// Применить матрицы к fixed-function стеку (профиль 2.0).
    void SyncFixedFunctionMatrices();
    /// Загрузить матрицы в uniform'ы активной программы (3.3+).
    void UploadMatrices();
    /// Активная программа (current или default).
    ShaderHandle ActiveShader();
    /// GLenum из DrawMode.
    GLenum ToGLMode(DrawMode mode);
    /// Настроить атрибуты вершин на scratch VBO (3.3+).
    void SetupVertexAttributes();
  } // namespace detail
#endif // RG_OPENGL_UNAVAILABLE

} // namespace Rinegine::Graphics::OpenGL