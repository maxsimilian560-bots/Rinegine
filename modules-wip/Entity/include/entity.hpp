#pragma once
/**
 * @file
 * @brief Entity — сущность мира: transform + характеристики + коллизии +
 * компоненты (графика/звук/ИИ/физика/логика).
 *
 * Порт концепта RG_Entity (0.2.2) в новый стиль: вместо жёстких полей
 * pos/rotate/size — Transform, вместо RG_Collisions — AABB Bounds,
 * подсистемы подключаются компонентами (Component). Владеет компонентами;
 * объекты подсистем (Graphics::Object/Sound::SoundEntity) принадлежат
 * сценам World.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "component.hpp"

namespace Rinegine::Entity {

  /// Сущность мира.
  class Entity {
  public:
    K::String name;                 ///< имя для отладки/логов
    uint32_t id = 0;                ///< id в мире (выставляет World)
    EntityType type = EntityType::Default; ///< тип сущности
    Transform transform;            ///< позиция/поворот/масштаб
    Bounds bounds;                  ///< полуразмеры AABB
    K::vec4<float> color{ 1, 1, 1, 1 }; ///< цвет/тинт
    bool visible = true;            ///< рисуется ли
    bool enabled = true;            ///< обновляется ли
    bool solid = true;              ///< участвует в коллизиях

    /// Добавить компонент (сущность владеет). Возвращает указатель.
    Component* AddComponent(Component* c) {
      if (c) components.push_back(c);
      return c;
    }

    /// Графический компонент (первый GraphicsComponent).
    GraphicsComponent* GetGraphics() const {
      for (size_t i = 0; i < components.size(); ++i)
        if (auto* g = dynamic_cast<GraphicsComponent*>(components[i])) return g;
      return nullptr;
    }
    /// Звуковой компонент (первый SoundComponent).
    SoundComponent* GetSound() const {
      for (size_t i = 0; i < components.size(); ++i)
        if (auto* s = dynamic_cast<SoundComponent*>(components[i])) return s;
      return nullptr;
    }

    /// Число компонентов.
    size_t ComponentCount() const { return components.size(); }
    /// Компонент по индексу.
    Component* GetComponent(size_t i) const { return components[i]; }

    /// Покадровое обновление компонентов.
    void Update(float dt) {
      if (!enabled) return;
      for (size_t i = 0; i < components.size(); ++i)
        components[i]->Update(dt);
    }

    /// Синхронизировать transform со всеми компонентами.
    void SyncComponents() {
      for (size_t i = 0; i < components.size(); ++i)
        components[i]->Sync(transform);
    }

    /// Мировой AABB.
    Aabb GetAabb() const { return Aabb::From(transform, bounds); }

    ~Entity() {
      for (size_t i = 0; i < components.size(); ++i) delete components[i];
      components.clear();
    }

  private:
    K::Array<Component*> components; ///< компоненты (владение)
  };

} // namespace Rinegine::Entity