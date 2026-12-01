#pragma once
/**
 * @file
 * @brief Transform сущности и AABB-коллизии.
 *
 * Transform — позиция/поворот/масштаб (градусы, как в Graphics).
 * Bounds — полуразмеры локального AABB; мировой AABB = position ±
 * half*scale. Overlap/Penetration — тест и разрешение коллизий.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "defined.hpp"

namespace Rinegine::Entity {

  /// Преобразование сущности в мире.
  struct Transform {
    K::vec3<float> position{ 0, 0, 0 };  ///< мировая позиция
    K::vec3<float> rotation{ 0, 0, 0 };  ///< поворот в градусах (X,Y,Z)
    K::vec3<float> scale{ 1, 1, 1 };     ///< масштаб
  };

  /// Локальные полуразмеры AABB (коллизии).
  struct Bounds {
    K::vec3<float> half{ 0.5f, 0.5f, 0.5f }; ///< полуразмеры по осям
  };

  /// Осевой AABB (min/max).
  struct Aabb {
    K::vec3<float> min{ 0, 0, 0 };
    K::vec3<float> max{ 0, 0, 0 };

    /// Мировой AABB сущности: position ± half*scale.
    static Aabb From(const Transform& t, const Bounds& b) {
      Aabb out;
      out.min.x = t.position.x - b.half.x * t.scale.x;
      out.min.y = t.position.y - b.half.y * t.scale.y;
      out.min.z = t.position.z - b.half.z * t.scale.z;
      out.max.x = t.position.x + b.half.x * t.scale.x;
      out.max.y = t.position.y + b.half.y * t.scale.y;
      out.max.z = t.position.z + b.half.z * t.scale.z;
      return out;
    }

    /// Пересечение двух AABB.
    bool Overlaps(const Aabb& o) const {
      return min.x < o.max.x && max.x > o.min.x &&
             min.y < o.max.y && max.y > o.min.y &&
             min.z < o.max.z && max.z > o.min.z;
    }
  };

  /// Вектор минимального выталкивания a из b (по оси наименьшего проникновения).
  /// Нулевой вектор, если пересечения нет.
  inline K::vec3<float> Penetration(const Aabb& a, const Aabb& b) {
    if (!a.Overlaps(b)) return K::vec3<float>{ 0, 0, 0 };
    // Проникновение по каждой оси (в обе стороны).
    const float px_pos = b.max.x - a.min.x; // толкнуть a в +X
    const float px_neg = a.max.x - b.min.x; // толкнуть a в -X
    const float py_pos = b.max.y - a.min.y;
    const float py_neg = a.max.y - b.min.y;
    const float pz_pos = b.max.z - a.min.z;
    const float pz_neg = a.max.z - b.min.z;
    float best = px_pos;
    K::vec3<float> out{ px_pos, 0, 0 };
    if (px_neg < best) { best = px_neg; out = K::vec3<float>{ -px_neg, 0, 0 }; }
    if (py_pos < best) { best = py_pos; out = K::vec3<float>{ 0, py_pos, 0 }; }
    if (py_neg < best) { best = py_neg; out = K::vec3<float>{ 0, -py_neg, 0 }; }
    if (pz_pos < best) { best = pz_pos; out = K::vec3<float>{ 0, 0, pz_pos }; }
    if (pz_neg < best) { best = pz_neg; out = K::vec3<float>{ 0, 0, -pz_neg }; }
    return out;
  }

} // namespace Rinegine::Entity