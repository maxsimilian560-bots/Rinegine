#pragma once
/**
 * @file
 * @brief Material — свойства поверхности/рендер сущности (порт RG_Material).
 *
 * Оборачивает шейдер Graphics (ShaderHandle) и параметры tint/металлик/
 * шероховатость. Не вызывает GPU в конструкторе — материал можно создавать
 * до инициализации бэкенда; шейдер применяется при отрисовке. Значение
 * shader=0 означает встроенный шейдер бэкенда.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "transform.hpp"

namespace Rinegine::Entity {

  /// Материал поверхности сущности.
  class Material {
  public:
    K::String name;                 ///< имя материала
    Graphics::ShaderHandle shader = 0; ///< шейдер (0 = встроенный)
    K::vec4<float> tint{ 1, 1, 1, 1 }; ///< цвет/тинт
    float metallic = 0;             ///< металличность [0,1]
    float roughness = 1;            ///< шероховатость [0,1]

    Material() = default;
    explicit Material(Graphics::ShaderHandle sh) : shader(sh) {}

    /// Установить шейдер.
    void SetShader(Graphics::ShaderHandle sh) { shader = sh; }
    /// Шейдер материала.
    Graphics::ShaderHandle GetShader() const { return shader; }
    /// Установить тинт.
    void SetTint(K::vec4<float> c) { tint = c; }
    /// Тинт материала.
    K::vec4<float> GetTint() const { return tint; }

    /// Применить материал к графическому объекту (тинт → цвет объекта).
    void Apply(Graphics::Object* obj) const {
      if (obj) obj->color = tint;
    }
  };

} // namespace Rinegine::Entity