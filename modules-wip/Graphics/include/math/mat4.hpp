#pragma once
/**
 * @file
 * @brief mat4 — статическая матрица 4×4 (float, column-major, как в GLSL/OpenGL).
 *
 * «Статическая» = фиксированный размер без кучи: 16 float внутри объекта,
 * в отличие от heap-ориентированной Kernel::Matrix. Это горячий тип для
 * per-frame преобразований (model/view/projection).
 *
 * Оптимизация:
 *  - baseline x86-64 (SSE2 гарантирован архитектурой): умножение mat4×mat4
 *    и mat4×vec4 через _mm_* интринсики;
 *  - задаток под AVX: макрос RG_MATH_AVX (+ -mavx) включает 256-битный путь
 *    (две колонки за проход); без макроса код не требует AVX;
 *  - остальные архитектуры и constant-evaluation: скалярный путь.
 *
 * Хранение: m[col][row], data[16] — непрерывный column-major массив,
 * совместимый с glUniformMatrix4fv / Vulkan / HLSL (при загрузке в HLSL
 * требуется транспонирование — см. документацию бэкенда DirectX).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsMath
 */

#if defined(__x86_64__) || defined(_M_X64)
  #include <emmintrin.h> // SSE2 — baseline x86-64
  #define RG_MAT4_SSE2 1
  #if defined(RG_MATH_AVX) && defined(__AVX__)
    #include <immintrin.h>
    #define RG_MAT4_AVX 1
  #endif
#endif

namespace Rinegine::Graphics {

  /// Статическая матрица 4×4, column-major (m[col][row]).
  struct alignas(16) mat4 {
    union {
      float m[4][4];   ///< m[col][row]
      float data[16];  ///< непрерывное представление для GPU-загрузки
    };

    /// Единичная матрица (как mat4() в GLSL).
    constexpr mat4()
      : m{ { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } {}

    /// Диагональная матрица (diag на главной диагонали).
    explicit constexpr mat4(float diag)
      : m{ { diag, 0, 0, 0 }, { 0, diag, 0, 0 }, { 0, 0, diag, 0 }, { 0, 0, 0, diag } } {}

    /// Копия 16 float в column-major порядке.
    explicit constexpr mat4(const float* src) : m{} {
      for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
          m[c][r] = src[c * 4 + r];
    }

    /// Матрица из четырёх колонок.
    constexpr mat4(Kernel::vec4<float> c0, Kernel::vec4<float> c1,
                   Kernel::vec4<float> c2, Kernel::vec4<float> c3)
      : m{ { c0.x, c0.y, c0.z, c0.w }, { c1.x, c1.y, c1.z, c1.w },
           { c2.x, c2.y, c2.z, c2.w }, { c3.x, c3.y, c3.z, c3.w } } {}

    /// Единичная матрица.
    static constexpr mat4 identity() { return mat4(); }
    /// Нулевая матрица.
    static constexpr mat4 zero() { return mat4(0.0f); }

    /// Указатель на column-major данные (для glUniformMatrix4fv и т.п.).
    constexpr float* ptr() { return data; }
    /// Константный указатель на column-major данные.
    constexpr const float* ptr() const { return data; }

    /// Колонка col (сырой указатель из 4 float).
    constexpr float* operator[](size_t col) { return m[col]; }
    /// Константная колонка col.
    constexpr const float* operator[](size_t col) const { return m[col]; }

    /// Элемент в математической нотации (row, col).
    constexpr float& at(size_t row, size_t col) { return m[col][row]; }
    /// Константный элемент (row, col).
    constexpr const float& at(size_t row, size_t col) const { return m[col][row]; }

    /// Колонка col как vec4.
    constexpr Kernel::vec4<float> column(size_t col) const {
      return { m[col][0], m[col][1], m[col][2], m[col][3] };
    }
    /// Строка row как vec4.
    constexpr Kernel::vec4<float> row(size_t row) const {
      return { m[0][row], m[1][row], m[2][row], m[3][row] };
    }

    /// Умножение mat4×mat4 (SSE2/AVX на x86-64, скалярно в constexpr).
    constexpr mat4 operator*(const mat4& rhs) const {
#if defined(RG_MAT4_SSE2)
      if (!__builtin_is_constant_evaluated()) {
        mat4 out;
  #if defined(RG_MAT4_AVX)
        // AVX: две соседние колонки результата за проход (256 бит).
        // Колонка lhs дублируется в оба 128-битных лейна.
        for (int j = 0; j < 4; j += 2) {
          __m256 acc = _mm256_setzero_ps();
          for (int k = 0; k < 4; ++k) {
            const __m128 ak = _mm_load_ps(m[k]);
            const __m256 a2 = _mm256_set_m128(ak, ak);
            const __m256 b2 = _mm256_set_m128(
              _mm_set1_ps(rhs.m[j + 1][k]), _mm_set1_ps(rhs.m[j][k]));
            acc = _mm256_add_ps(acc, _mm256_mul_ps(a2, b2));
          }
          _mm256_storeu_ps(out.m[j], acc);
        }
  #else
        // SSE2: колонка результата = сумма колонок lhs, взвешенных rhs.
        for (int j = 0; j < 4; ++j) {
          __m128 acc = _mm_setzero_ps();
          for (int k = 0; k < 4; ++k) {
            const __m128 ak = _mm_load_ps(m[k]);
            const __m128 bk = _mm_set1_ps(rhs.m[j][k]);
            acc = _mm_add_ps(acc, _mm_mul_ps(ak, bk));
          }
          _mm_store_ps(out.m[j], acc);
        }
  #endif
        return out;
      }
#endif
      mat4 out = zero();
      for (int j = 0; j < 4; ++j)
        for (int k = 0; k < 4; ++k)
          for (int i = 0; i < 4; ++i)
            out.m[j][i] += m[k][i] * rhs.m[j][k];
      return out;
    }

    /// Умножение с присваиванием.
    mat4& operator*=(const mat4& rhs) {
      *this = *this * rhs;
      return *this;
    }

    /// Преобразование вектора: result = M * v (колонки взвешиваются v[k]).
    constexpr Kernel::vec4<float> operator*(Kernel::vec4<float> v) const {
#if defined(RG_MAT4_SSE2)
      if (!__builtin_is_constant_evaluated()) {
        __m128 acc = _mm_setzero_ps();
        const __m128 vv = _mm_loadu_ps(v.data);
        alignas(16) float tmp[4];
        _mm_store_ps(tmp, vv);
        for (int k = 0; k < 4; ++k)
          acc = _mm_add_ps(acc, _mm_mul_ps(_mm_load_ps(m[k]), _mm_set1_ps(tmp[k])));
        Kernel::vec4<float> out;
        _mm_storeu_ps(out.data, acc);
        return out;
      }
#endif
      return { m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z + m[3][0] * v.w,
               m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z + m[3][1] * v.w,
               m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z + m[3][2] * v.w,
               m[0][3] * v.x + m[1][3] * v.y + m[2][3] * v.z + m[3][3] * v.w };
    }

    /// Поэлементное сравнение.
    constexpr bool operator==(const mat4& rhs) const {
      for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
          if (m[c][r] != rhs.m[c][r]) return false;
      return true;
    }
    /// Поэлементное неравенство.
    constexpr bool operator!=(const mat4& rhs) const { return !(*this == rhs); }

    /// Транспонированная копия.
    constexpr mat4 transposed() const {
      mat4 out;
      for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
          out.m[c][r] = m[r][c];
      return out;
    }

  private:
    /// Минор 3×3 (column-major) без строки skip_row и колонки skip_col.
    static constexpr void minor3(const mat4& src, int skip_row, int skip_col,
                                 float* dst) {
      int d = 0;
      for (int c = 0; c < 4; ++c) {
        if (c == skip_col) continue;
        for (int r = 0; r < 4; ++r) {
          if (r == skip_row) continue;
          dst[d++] = src.m[c][r];
        }
      }
    }
    /// Определитель 3×3 (column-major).
    static constexpr float det3(const float* a) {
      return a[0] * (a[4] * a[8] - a[7] * a[5])
           - a[3] * (a[1] * a[8] - a[7] * a[2])
           + a[6] * (a[1] * a[5] - a[4] * a[2]);
    }

  public:
    /// Определитель (разложение по первой строке).
    constexpr float determinant() const {
      float det = 0;
      for (int c = 0; c < 4; ++c) {
        float mn[9];
        minor3(*this, 0, c, mn);
        const float sign = (c % 2 == 0) ? 1.0f : -1.0f;
        det += sign * m[c][0] * det3(mn);
      }
      return det;
    }

    /// Обратная матрица через союзную (adjugate).
    /// Вырожденная матрица (det == 0) → нулевая матрица; для проверки
    /// используй determinant() заранее. Редкая операция (не горячий путь).
    constexpr mat4 inverted() const {
      const float det = determinant();
      if (det == 0.0f) return zero();
      mat4 cof;
      for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
          float mn[9];
          minor3(*this, r, c, mn);
          const float sign = ((r + c) % 2 == 0) ? 1.0f : -1.0f;
          cof.m[c][r] = sign * det3(mn);
        }
      }
      const mat4 adj = cof.transposed();
      mat4 out;
      const float inv_det = 1.0f / det;
      for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
          out.m[c][r] = adj.m[c][r] * inv_det;
      return out;
    }
  };

  static_assert(sizeof(mat4) == 64, "mat4 must stay a packed 64-byte static type");
  static_assert(alignof(mat4) == 16, "mat4 must stay 16-byte aligned for SSE");

} // namespace Rinegine::Graphics