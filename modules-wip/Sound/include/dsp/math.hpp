#pragma once
/**
 * @file
 * @brief DSP-математика звука: векторные хелперы, затухание, панорама,
 * Доплер, направление на источник. Всё constexpr/inline, без std.
 *
 * Конвенции пространства: как в Graphics — слушатель смотрит вдоль
 * forward (по умолчанию (0,0,-1)), up = (0,1,0). Азимут: 0 = прямо,
 * положительный = справа (радианы, [-pi, pi]); элевация: вверх плюс.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /// Пи (float).
  constexpr float Pi = 3.14159265358979323846f;

  /// Ограничение значения диапазоном [lo, hi].
  constexpr float Clamp(float x, float lo, float hi) {
    return x < lo ? lo : (x > hi ? hi : x);
  }

  /// Линейная интерполяция.
  constexpr float Lerp(float a, float b, float t) { return a + (b - a) * t; }

  /// Децибелы → линейный коэффициент (0 dB = 1).
  inline float DbToGain(float db) { return __builtin_powf(10.0f, db / 20.0f); }

  /// Линейный коэффициент → децибелы (gain <= 0 → -100 dB).
  inline float GainToDb(float gain) {
    return gain > 0.0f ? 20.0f * __builtin_log10f(gain) : -100.0f;
  }

  /// Скалярное произведение vec3.
  constexpr float Dot(Kernel::vec3<float> a, Kernel::vec3<float> b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
  }

  /// Векторное произведение vec3.
  constexpr Kernel::vec3<float> Cross(Kernel::vec3<float> a, Kernel::vec3<float> b) {
    return Kernel::vec3<float>(a.y * b.z - a.z * b.y,
                               a.z * b.x - a.x * b.z,
                               a.x * b.y - a.y * b.x);
  }

  /// Длина vec3.
  inline float Length(Kernel::vec3<float> v) { return __builtin_sqrtf(Dot(v, v)); }

  /// Нормализация vec3 (нулевой вектор остаётся нулевым).
  inline Kernel::vec3<float> Normalize(Kernel::vec3<float> v) {
    const float len = Length(v);
    if (len < 1e-9f) return Kernel::vec3<float>(0, 0, 0);
    return Kernel::vec3<float>(v.x / len, v.y / len, v.z / len);
  }

  /// Модель затухания громкости с расстоянием (аналог OpenAL-моделей).
  enum class AttenuationModel {
    Off,          ///< без затухания (gain = 1)
    Inverse,      ///< ref / (ref + rolloff*(d - ref)), d >= ref
    Linear,       ///< (max - d) / (max - ref) в [ref, max], вне — 1/0
    Exponential   ///< (d / ref)^(-rolloff), d >= ref
  };

  /**
   * @brief Коэффициент затухания по расстоянию.
   * @param model модель затухания
   * @param dist дистанция до источника (м)
   * @param ref_dist опорная дистанция (gain=1 ближе неё)
   * @param max_dist граница затухания для Linear
   * @param rolloff скорость спада
   */
  inline float DistanceGain(AttenuationModel model, float dist,
                            float ref_dist, float max_dist, float rolloff) {
    if (dist < 0) dist = 0;
    if (ref_dist < 1e-6f) ref_dist = 1e-6f;
    switch (model) {
      case AttenuationModel::Off:
        return 1.0f;
      case AttenuationModel::Inverse: {
        const float d = dist < ref_dist ? ref_dist : dist;
        return ref_dist / (ref_dist + rolloff * (d - ref_dist));
      }
      case AttenuationModel::Linear: {
        if (max_dist <= ref_dist) return dist <= ref_dist ? 1.0f : 0.0f;
        if (dist <= ref_dist) return 1.0f;
        if (dist >= max_dist) return 0.0f;
        return (max_dist - dist) / (max_dist - ref_dist);
      }
      case AttenuationModel::Exponential: {
        const float d = dist < ref_dist ? ref_dist : dist;
        return __builtin_powf(d / ref_dist, -rolloff);
      }
    }
    return 1.0f;
  }

  /**
   * @brief Equal-power панорама по азимуту (L^2 + R^2 = 1).
   * @param azimuth радианы, 0 = прямо, плюс = справа; тыл сворачивается
   * вправо/влево по знаку sin(азимута)
   * @param left[out] коэффициент левого канала
   * @param right[out] коэффициент правого канала
   */
  inline void EqualPowerPan(float azimuth, float& left, float& right) {
    const float p = Clamp(__builtin_sinf(azimuth), -1.0f, 1.0f);
    const float angle = (p + 1.0f) * (Pi / 4.0f);
    left = __builtin_cosf(angle);
    right = __builtin_sinf(angle);
  }

  /**
   * @brief Множитель частоты Доплера.
   * @param source_vel скорость источника (м/с)
   * @param listener_vel скорость слушателя (м/с)
   * @param dir_unit единичный вектор ОТ слушателя К источнику
   * @param speed_of_sound скорость звука (м/с), по умолчанию 343.3
   *
   * f' = f * (c + v_listener·dir) / (c + v_source·dir): сближение
   * (проекция скорости источника на dir отрицательна) повышает частоту.
   * Скорости ограничены 0.9c, результат — диапазоном [0.5, 2].
   */
  inline float DopplerRatio(Kernel::vec3<float> source_vel,
                            Kernel::vec3<float> listener_vel,
                            Kernel::vec3<float> dir_unit,
                            float speed_of_sound = 343.3f) {
    const float c = speed_of_sound;
    const float vl = Clamp(Dot(listener_vel, dir_unit), -0.9f * c, 0.9f * c);
    const float vs = Clamp(Dot(source_vel, dir_unit), -0.9f * c, 0.9f * c);
    const float ratio = (c + vl) / (c + vs);
    return Clamp(ratio, 0.5f, 2.0f);
  }

  /// Направление на источник в системе координат слушателя.
  struct Direction {
    float azimuth = 0;    ///< радианы, 0 = прямо, плюс = справа
    float elevation = 0;  ///< радианы, плюс = вверх
    float distance = 0;   ///< метры
  };

  /// Базис слушателя: forward/up (ненормализованные допустимы).
  struct ListenerBasis {
    Kernel::vec3<float> position{ 0, 0, 0 };
    Kernel::vec3<float> forward{ 0, 0, -1 };
    Kernel::vec3<float> up{ 0, 1, 0 };
    Kernel::vec3<float> velocity{ 0, 0, 0 };
  };

  /// Вычислить направление из базиса слушателя на мировую точку.
  inline Direction ComputeDirection(const ListenerBasis& listener,
                                    Kernel::vec3<float> point) {
    const Kernel::vec3<float> d = point - listener.position;
    Direction dir;
    dir.distance = Length(d);
    if (dir.distance < 1e-9f) return dir;
    const Kernel::vec3<float> f = Normalize(listener.forward);
    const Kernel::vec3<float> u = Normalize(listener.up);
    const Kernel::vec3<float> r = Normalize(Cross(f, u));
    const Kernel::vec3<float> dn = d * (1.0f / dir.distance);
    dir.azimuth = __builtin_atan2f(Dot(dn, r), Dot(dn, f));
    dir.elevation = __builtin_asinf(Clamp(Dot(dn, u), -1.0f, 1.0f));
    return dir;
  }

} // namespace Rinegine::Sound