#pragma once
/**
 * @file
 * @brief MeshObject — именованный 3D-меш как объект сцены («мэш» из
 * иерархии Object). Имя MeshObject, потому что Mesh — уже занят структурой
 * данных вершин/индексов в backend/api.hpp (часть ABI бэкендов).
 *
 * Удобные SetGeometry/GetGeometry поверх Object3D::geometry.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// 3D-меш как объект сцены (наследник Object3D).
  class MeshObject : public Object3D {
  public:
    MeshObject() = default;
    explicit MeshObject(const Mesh& mesh) { geometry = mesh; }

    /// Заменить геометрию (CPU-копия).
    void SetGeometry(const Mesh& mesh) { geometry = mesh; }
    /// Текущая геометрия.
    const Mesh& GetGeometry() const { return geometry; }
  };

} // namespace Rinegine::Graphics