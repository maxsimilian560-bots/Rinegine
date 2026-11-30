#pragma once
/**
 * @file
 * @brief Camera — камера сцены: видовая и проекционная матрицы через
 * универсальный контракт текущего бэкенда.
 *
 * View = поворот на -rotation (X→Y→Z), затем перенос на -position
 * (орбитальная камера вокруг начала координат). Projection — перспектива
 * (fovy в ГРАДУСАХ) или орто. Apply() вызывается сценой перед отрисовкой.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /// Камера: позиция/поворот + режим проекции.
  class Camera {
  public:
    enum class Mode { Perspective, Ortho };

    Kernel::vec3<float> position{ 0, 0, 5 }; ///< позиция камеры
    Kernel::vec3<float> rotation{ 0, 0, 0 }; ///< поворот в градусах
    Mode mode = Mode::Perspective;           ///< режим проекции

    float fovy = 45.0f;      ///< вертикальный угол перспективы (градусы)
    float aspect = 4.0f / 3.0f; ///< отношение ширина/высота
    float near_plane = 0.1f; ///< ближняя плоскость
    float far_plane = 100.0f; ///< дальняя плоскость

    float ortho_left = -1, ortho_right = 1;   ///< орто-границы
    float ortho_bottom = -1, ortho_top = 1;

    /// Применить View и Projection к текущему бэкенду.
    void Apply() {
      Renderer& r = GetRenderer();
      r.SetMatrixMode(MatrixMode::View);
      r.LoadIdentity();
      if (rotation.x != 0) r.Rotatef(-rotation.x, 1, 0, 0);
      if (rotation.y != 0) r.Rotatef(-rotation.y, 0, 1, 0);
      if (rotation.z != 0) r.Rotatef(-rotation.z, 0, 0, 1);
      r.Translatef(-position.x, -position.y, -position.z);
      r.SetMatrixMode(MatrixMode::Projection);
      if (mode == Mode::Perspective)
        r.Perspective(fovy, aspect, near_plane, far_plane);
      else
        r.Ortho(ortho_left, ortho_right, ortho_bottom, ortho_top, near_plane, far_plane);
    }
  };

} // namespace Rinegine::Graphics