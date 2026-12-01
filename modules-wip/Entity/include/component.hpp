#pragma once
/**
 * @file
 * @brief Компоненты сущности: интеграция подсистем (Graphics, Sound).
 *
 * Component — базовый интерфейс (Update/Sync). GraphicsComponent
 * оборачивает Graphics::Object (визуал), SoundComponent —
 * Sound::SoundEntity (звук). Объекты принадлежат сценам World
 * (Graphics::Scene / Sound::AudioScene); компонент хранит ссылку и
 * синхронизирует transform сущности с подсистемой. Расширяемо:
 * ИИ/физика/логика — новые наследники Component.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "transform.hpp"

namespace Rinegine::Entity {

  /// Базовый компонент сущности.
  class Component {
  public:
    virtual ~Component() = default;
    /// Покадровая логика компонента.
    virtual void Update(float dt) { (void)dt; }
    /// Синхронизация transform сущности с подсистемой.
    virtual void Sync(const Transform& t) { (void)t; }
  };

  /// Графический компонент: оборачивает Graphics::Object.
  class GraphicsComponent : public Component {
    Graphics::Object* object = nullptr; ///< визуал (владеет Graphics::Scene)
  public:
    GraphicsComponent() = default;
    explicit GraphicsComponent(Graphics::Object* obj) : object(obj) {}

    /// Привязать объект (добавляется в сцену World).
    void Attach(Graphics::Object* obj) { object = obj; }
    /// Привязанный объект.
    Graphics::Object* GetObject() const { return object; }

    void Sync(const Transform& t) override {
      if (!object) return;
      object->position = t.position;
      object->rotation = t.rotation;
      object->scale = t.scale;
    }
  };

  /// Звуковой компонент: оборачивает Sound::SoundEntity.
  class SoundComponent : public Component {
    Sound::SoundEntity* sound = nullptr; ///< звук (владеет AudioScene)
  public:
    SoundComponent() = default;
    explicit SoundComponent(Sound::SoundEntity* s) : sound(s) {}

    /// Привязать звуковую сущность (добавляется в AudioScene World).
    void Attach(Sound::SoundEntity* s) { sound = s; }
    /// Привязанная звуковая сущность.
    Sound::SoundEntity* GetSound() const { return sound; }

    void Sync(const Transform& t) override {
      if (!sound) return;
      sound->position = t.position;
    }
  };

} // namespace Rinegine::Entity