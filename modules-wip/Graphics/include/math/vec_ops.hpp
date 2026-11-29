#pragma once
/**
 * @file
 * @brief Векторные операции над Kernel::vec2/vec3/vec4: dot, cross, length,
 * normalize, distance, mix, reflect, покомпонентные min/max/clamp.
 *
 * Типы векторов берутся из ядра (Kernel::vec2/vec3/vec4), сами операции —
 * свободные функции в Rinegine::Graphics в стиле GLSL. std не используется:
 * квадратный корень — __builtin_sqrtf/__builtin_sqrt (clang/GCC/MinGW).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsMath
 */

namespace Rinegine::Graphics {

  /// Скалярное произведение vec2.
  template <class T>
  constexpr T dot(Kernel::vec2<T> a, Kernel::vec2<T> b) {
    return a.x * b.x + a.y * b.y;
  }
  /// Скалярное произведение vec3.
  template <class T>
  constexpr T dot(Kernel::vec3<T> a, Kernel::vec3<T> b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
  }
  /// Скалярное произведение vec4.
  template <class T>
  constexpr T dot(Kernel::vec4<T> a, Kernel::vec4<T> b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  }

  /// Векторное произведение vec3 (правая тройка).
  template <class T>
  constexpr Kernel::vec3<T> cross(Kernel::vec3<T> a, Kernel::vec3<T> b) {
    return { a.y * b.z - a.z * b.y,
             a.z * b.x - a.x * b.z,
             a.x * b.y - a.y * b.x };
  }

  /// Квадрат длины vec2 (без корня — constexpr и без потерь точности).
  template <class T>
  constexpr T length_squared(Kernel::vec2<T> v) { return dot(v, v); }
  /// Квадрат длины vec3.
  template <class T>
  constexpr T length_squared(Kernel::vec3<T> v) { return dot(v, v); }
  /// Квадрат длины vec4.
  template <class T>
  constexpr T length_squared(Kernel::vec4<T> v) { return dot(v, v); }

  namespace detail {
    /// Корень без std: float-путь через sqrtf, double-путь через sqrt.
    template <class T>
    inline T sqrt_scalar(T v) {
      if constexpr (sizeof(T) <= sizeof(float))
        return static_cast<T>(__builtin_sqrtf(static_cast<float>(v)));
      else
        return static_cast<T>(__builtin_sqrt(static_cast<double>(v)));
    }
  }

  /// Длина vec2.
  template <class T>
  inline T length(Kernel::vec2<T> v) { return detail::sqrt_scalar(length_squared(v)); }
  /// Длина vec3.
  template <class T>
  inline T length(Kernel::vec3<T> v) { return detail::sqrt_scalar(length_squared(v)); }
  /// Длина vec4.
  template <class T>
  inline T length(Kernel::vec4<T> v) { return detail::sqrt_scalar(length_squared(v)); }

  /// Расстояние между двумя vec2.
  template <class T>
  inline T distance(Kernel::vec2<T> a, Kernel::vec2<T> b) { return length(a - b); }
  /// Расстояние между двумя vec3.
  template <class T>
  inline T distance(Kernel::vec3<T> a, Kernel::vec3<T> b) { return length(a - b); }
  /// Расстояние между двумя vec4.
  template <class T>
  inline T distance(Kernel::vec4<T> a, Kernel::vec4<T> b) { return length(a - b); }

  /// Нормализация vec2; нулевой вектор возвращается без изменений.
  template <class T>
  inline Kernel::vec2<T> normalize(Kernel::vec2<T> v) {
    const T len = length(v);
    if (len == T(0)) return v;
    return v / len;
  }
  /// Нормализация vec3; нулевой вектор возвращается без изменений.
  template <class T>
  inline Kernel::vec3<T> normalize(Kernel::vec3<T> v) {
    const T len = length(v);
    if (len == T(0)) return v;
    return v / len;
  }
  /// Нормализация vec4; нулевой вектор возвращается без изменений.
  template <class T>
  inline Kernel::vec4<T> normalize(Kernel::vec4<T> v) {
    const T len = length(v);
    if (len == T(0)) return v;
    return v / len;
  }

  /// Линейная интерполяция vec2: a*(1-t)+b*t.
  template <class T>
  constexpr Kernel::vec2<T> mix(Kernel::vec2<T> a, Kernel::vec2<T> b, T t) {
    return a * (T(1) - t) + b * t;
  }
  /// Линейная интерполяция vec3.
  template <class T>
  constexpr Kernel::vec3<T> mix(Kernel::vec3<T> a, Kernel::vec3<T> b, T t) {
    return a * (T(1) - t) + b * t;
  }
  /// Линейная интерполяция vec4.
  template <class T>
  constexpr Kernel::vec4<T> mix(Kernel::vec4<T> a, Kernel::vec4<T> b, T t) {
    return a * (T(1) - t) + b * t;
  }

  /// Отражение vec3 incident относительно нормали n (n должна быть нормализована).
  template <class T>
  constexpr Kernel::vec3<T> reflect(Kernel::vec3<T> incident, Kernel::vec3<T> n) {
    return incident - n * (T(2) * dot(incident, n));
  }
  /// Отражение vec2 incident относительно нормали n.
  template <class T>
  constexpr Kernel::vec2<T> reflect(Kernel::vec2<T> incident, Kernel::vec2<T> n) {
    return incident - n * (T(2) * dot(incident, n));
  }

  /// Покомпонентный минимум vec2.
  template <class T>
  constexpr Kernel::vec2<T> min(Kernel::vec2<T> a, Kernel::vec2<T> b) {
    return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y };
  }
  /// Покомпонентный минимум vec3.
  template <class T>
  constexpr Kernel::vec3<T> min(Kernel::vec3<T> a, Kernel::vec3<T> b) {
    return { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z };
  }
  /// Покомпонентный максимум vec2.
  template <class T>
  constexpr Kernel::vec2<T> max(Kernel::vec2<T> a, Kernel::vec2<T> b) {
    return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y };
  }
  /// Покомпонентный максимум vec3.
  template <class T>
  constexpr Kernel::vec3<T> max(Kernel::vec3<T> a, Kernel::vec3<T> b) {
    return { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z };
  }
  /// Покомпонентное ограничение vec3 диапазоном [lo, hi].
  template <class T>
  constexpr Kernel::vec3<T> clamp(Kernel::vec3<T> v, Kernel::vec3<T> lo, Kernel::vec3<T> hi) {
    return min(max(v, lo), hi);
  }
  /// Покомпонентное ограничение vec2 диапазоном [lo, hi].
  template <class T>
  constexpr Kernel::vec2<T> clamp(Kernel::vec2<T> v, Kernel::vec2<T> lo, Kernel::vec2<T> hi) {
    return min(max(v, lo), hi);
  }

  /// Градусы → радианы.
  template <class T>
  constexpr T radians(T degrees) {
    return degrees * T(0.017453292519943295);
  }
  /// Радианы → градусы.
  template <class T>
  constexpr T degrees(T radians) {
    return radians * T(57.29577951308232);
  }

} // namespace Rinegine::Graphics