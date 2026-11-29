#pragma once
/**
 * @file
 * @brief Универсальный API бэкендов рендера: общие типы и контракт имён.
 *
 * Каждый бэкенд — отдельное пространство имён
 * (Rinegine::Graphics::OpenGL / ::Vulkan / ::DirectX) с ОДИНАКОВЫМИ именами
 * функций и семантикой. Код верхнего уровня может переключать бэкенд
 * подменой пространства имён (или алиаса `namespace Backend = ...`).
 *
 * Контракт (минимум, реализуется каждым бэкендом):
 *  - Init(const BackendInitParams&) / Shutdown() / IsInit() / GetInfo()
 *  - CreateBuffer / BufferData / BindBuffer / DestroyBuffer
 *  - CreateTexture / TextureData / BindTexture / DestroyTexture
 *  - CreateShader / RecompileShader / UseShader / DestroyShader /
 *    SetUniformMat4 / SetUniformVec4 / SetUniformFloat / SetUniformInt
 *  - DrawArrays / DrawElements / DrawMesh / DrawPolygons / DrawText /
 *    SetVertexAttributes
 *  - LoadFont / DestroyFont (растр шрифтов — FreeType)
 *  - Clear / SetViewport / Present / SetVSync / ReadPixels
 *  - SetMatrixMode / LoadIdentity / LoadMatrixf / GetMatrix /
 *    Translatef / Rotatef / Scalef / Ortho / Frustum / Perspective
 *
 * Конвенции:
 *  - хэндлы — uint32_t, 0 = невалидный;
 *  - матрицы — статическая mat4 (column-major);
 *  - углы в функциях с суффиксом `f` (Translatef/Rotatef/...) — ГРАДУСЫ
 *    (наследие OpenGL fixed-function), в математическом слое — радианы;
 *  - цвет — vec4 (r,g,b,a) в диапазоне [0,1];
 *  - глубина clip-space: OpenGL [-1,1], Vulkan/DirectX [0,1] — бэкенд сам
 *    приводит матрицы проекции к своей конвенции (см. документацию бэкенда).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

namespace Rinegine::Graphics {

  /// Хэндл GPU-буфера (0 = невалидный).
  using BufferHandle = uint32_t;
  /// Хэндл текстуры (0 = невалидный).
  using TextureHandle = uint32_t;
  /// Хэндл шейдерной программы (0 = невалидный).
  using ShaderHandle = uint32_t;
  /// Хэндл шрифта (0 = невалидный).
  using FontHandle = uint32_t;

  /// Режим отрисовки примитивов.
  enum class DrawMode {
    Points,         ///< точки
    Lines,          ///< отрезки (пары вершин)
    LineStrip,      ///< ломаная
    Triangles,      ///< треугольники (тройки вершин)
    TriangleStrip,  ///< лента треугольников
    TriangleFan     ///< веер треугольников
  };

  /// Назначение GPU-буфера.
  enum class BufferTarget {
    Vertex,  ///< вершинный буфер
    Index    ///< индексный буфер
  };

  /// Вершина в универсальном формате: позиция + цвет + текстурные координаты.
  struct Vertex {
    Kernel::vec3<float> position;   ///< позиция (offset 0)
    Kernel::vec4<float> color;      ///< цвет rgba (offset 12)
    Kernel::vec2<float> texcoord;   ///< uv (offset 28)
  };
  static_assert(sizeof(Vertex) == 36, "Vertex layout is part of the backend ABI");

  /// Меш: вершины + опциональные индексы (uint32).
  struct Mesh {
    Kernel::Array<Vertex> vertices;    ///< вершины
    Kernel::Array<uint32_t> indices;   ///< индексы; пусто = draw arrays
  };

  /// Формат пикселей текстуры.
  enum class TextureFormat {
    R8,     ///< 1 байт на пиксель (красный/альфа-растр, шрифты)
    RGB8,   ///< 3 байта на пиксель
    RGBA8   ///< 4 байта на пиксель
  };

  /// Описание создаваемой текстуры.
  struct TextureDesc {
    uint32_t width = 0;              ///< ширина в пикселях
    uint32_t height = 0;             ///< высота в пикселях
    TextureFormat format = TextureFormat::RGBA8; ///< формат пикселей
    const BYTE* pixels = nullptr;    ///< данные (nullptr = пустая текстура)
    bool linear_filter = true;       ///< linear vs nearest
    bool repeat = false;             ///< repeat vs clamp-to-edge
  };

  /// Исходники шейдерной программы (GLSL для OpenGL; для Vulkan/DirectX —
  /// SPIR-V/DXBC или исходники HLSL — уточняется в документации бэкенда).
  struct ShaderSource {
    Kernel::String vertex;    ///< вершинный шейдер
    Kernel::String fragment;  ///< фрагментный шейдер
  };

  /// Слот матрицы преобразования.
  enum class MatrixMode {
    Model,       ///< модельная матрица
    View,        ///< видовая матрица
    Projection   ///< проекционная матрица
  };

  /// Биты очистки буферов (комбинируются |).
  enum class ClearBits : uint32_t {
    Color = 1,    ///< буфер цвета
    Depth = 2,    ///< буфер глубины
    Stencil = 4   ///< буфер трафарета
  };
  /// Комбинация битов очистки.
  constexpr uint32_t operator|(ClearBits a, ClearBits b) {
    return static_cast<uint32_t>(a) | static_cast<uint32_t>(b);
  }

  /// Сведения о бэкенде/драйвере.
  struct BackendInfo {
    Kernel::String name;      ///< "OpenGL" / "Vulkan" / "DirectX"
    Kernel::String version;   ///< строка версии API
    Kernel::String vendor;    ///< вендор драйвера
    Kernel::String renderer;  ///< имя рендерера
    uint32_t api_version = 0; ///< числовая версия (200/330/460 для GL)
  };

  /// Параметры инициализации бэкенда.
  struct BackendInitParams {
    void* native_display = nullptr; ///< платформенный дисплей (X11 Display*, ...)
    void* native_window = nullptr;  ///< платформенное окно (X11 Window, HWND, ...)
    uint32_t width = 1024;          ///< ширина поверхности
    uint32_t height = 720;          ///< высота поверхности
    int msaa = 0;                   ///< сэмплов MSAA (0 = выключено)
    bool vsync = true;              ///< вертикальная синхронизация
    uint32_t gl_version = 0;        ///< подсказка версии GL: 200/330/460, 0 = авто
  };

} // namespace Rinegine::Graphics