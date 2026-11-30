#pragma once
/**
 * @file
 * @brief Высокий уровень: базовый класс Object (референс 0.2.1
 * RG_Object::Standart, переведённый в CamelCase + namespace).
 *
 * Object — родитель всех рисуемых сущностей: transform (position/rotation/
 * scale), цвет, видимость, имя. Наследники: Sprite, Object3D, MeshObject,
 * Text, Background. Draw() вызывается сценой; OnBackendChanged() — при
 * runtime-переключении бэкенда (GPU-ресурсы старого бэкенда уже мертвы,
 * хэндлы нужно просто обнулить и пересоздать лениво).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

namespace Rinegine::Graphics {

  /**
   * @brief Базовый рисуемый объект сцены.
   *
   * Углы rotation — ГРАДУСЫ (как в backend-функциях *f); порядок поворотов
   * X→Y→Z. Transform применяется к слоту Model через ApplyTransform().
   */
  class Object {
  public:
    Kernel::vec3<float> position{ 0, 0, 0 };  ///< мировая позиция
    Kernel::vec3<float> rotation{ 0, 0, 0 };  ///< поворот в градусах (X,Y,Z)
    Kernel::vec3<float> scale{ 1, 1, 1 };     ///< масштаб
    Kernel::vec4<float> color{ 1, 1, 1, 1 };  ///< цвет/тинт rgba [0,1]
    bool visible = true;                      ///< рисуется ли объект
    GuiLink gui_link = GuiLink::NoLink;         ///< якорь GUI (None = обычный 3D/2D объект)
    Kernel::String name;                      ///< имя для отладки/логов

    virtual ~Object() = default;

    /// Отрисовка в текущем кадре (наследники переопределяют).
    virtual void Draw() {}

    /**
     * @brief Вызывается после SwitchBackend: старые GPU-хэндлы невалидны,
     * наследники обнуляют их и пересоздают ресурсы лениво при Draw().
     */
    virtual void OnBackendChanged() {}

    /// Применить transform объекта к слоту Model текущего бэкенда.
    void ApplyTransform() {
      Renderer& r = GetRenderer();
      r.SetMatrixMode(MatrixMode::Model);
      r.LoadIdentity();
      r.Translatef(position.x, position.y, position.z);
      if (rotation.x != 0) r.Rotatef(rotation.x, 1, 0, 0);
      if (rotation.y != 0) r.Rotatef(rotation.y, 0, 1, 0);
      if (rotation.z != 0) r.Rotatef(rotation.z, 0, 0, 1);
      r.Scalef(scale.x, scale.y, scale.z);
    }
  };

} // namespace Rinegine::Graphics