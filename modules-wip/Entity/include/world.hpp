#pragma once
/**
 * @file
 * @brief World — мир сущностей: управление, обновление, отрисовка, коллизии.
 *
 * Порт концепта RG_World (0.2.2) без voxel-специфики: мир владеет
 * сущностями (Entity), а Graphics::Scene и Sound::AudioScene — объектами
 * подсистем. Add регистрирует графику/звук сущности в сценах; Update
 * синхронизирует transform и обновляет логику; Draw рисует графику;
 * Move/SetPos разрешают AABB-коллизии выталкиванием по оси минимального
 * проникновения.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "entity.hpp"

namespace Rinegine::Entity {

  /// Мир сущностей.
  class World {
  public:
    Graphics::Scene scene;   ///< графика (владеет Object)
    Sound::AudioScene audio; ///< звук (владеет SoundEntity)

    World() = default;
    ~World() { Clear(); }

    /// Добавить сущность (мир владеет). Регистрирует графику/звук в сценах.
    Entity* Add(Entity* e) {
      if (!e) return nullptr;
      e->id = next_id_++;
      entities_.push_back(e);
      if (auto* g = e->GetGraphics())
        if (g->GetObject()) scene.Add(g->GetObject());
      if (auto* s = e->GetSound())
        if (s->GetSound()) audio.Add(s->GetSound());
      e->SyncComponents();
      return e;
    }

    /// Убрать и удалить сущность (и её объекты из сцен).
    void Remove(Entity* e) {
      if (!e) return;
      for (size_t i = 0; i < entities_.size(); ++i) {
        if (entities_[i] == e) {
          if (auto* g = e->GetGraphics())
            if (g->GetObject()) scene.Remove(g->GetObject());
          if (auto* s = e->GetSound())
            if (s->GetSound()) audio.Remove(s->GetSound());
          entities_.erase(i);
          delete e;
          return;
        }
      }
    }

    /// Удалить все сущности.
    void Clear() {
      for (size_t i = 0; i < entities_.size(); ++i) {
        Entity* e = entities_[i];
        if (auto* g = e->GetGraphics())
          if (g->GetObject()) scene.Remove(g->GetObject());
        if (auto* s = e->GetSound())
          if (s->GetSound()) audio.Remove(s->GetSound());
        delete e;
      }
      entities_.clear();
    }

    /// Число сущностей.
    size_t Count() const { return entities_.size(); }
    /// Сущность по индексу.
    Entity* At(size_t i) const { return entities_[i]; }

    /// Покадровое обновление: sync transform + логика + звук.
    void Update(float dt) {
      for (size_t i = 0; i < entities_.size(); ++i) {
        entities_[i]->SyncComponents();
        entities_[i]->Update(dt);
      }
      audio.Update(dt);
    }

    /// Отрисовка графики мира.
    void Draw() { scene.Draw(); }

    /// Переместить сущность на delta с разрешением коллизий.
    void Move(Entity* e, K::vec3<float> delta) {
      if (!e) return;
      SetPos(e, e->transform.position + delta);
    }

    /// Установить позицию с разрешением коллизий.
    void SetPos(Entity* e, K::vec3<float> pos) {
      if (!e) return;
      e->transform.position = pos;
      ResolveCollisions(e);
      e->SyncComponents();
    }

    /// Пересекаются ли AABB двух сущностей.
    bool Collides(const Entity* a, const Entity* b) const {
      if (!a || !b) return false;
      return a->GetAabb().Overlaps(b->GetAabb());
    }

  private:
    /// Вытолкнуть сущность из пересечений (несколько итераций).
    void ResolveCollisions(Entity* e) {
      if (!e->solid) return;
      for (int iter = 0; iter < 4; ++iter) {
        bool any = false;
        Aabb a = e->GetAabb();
        for (size_t i = 0; i < entities_.size(); ++i) {
          Entity* o = entities_[i];
          if (o == e || !o->solid) continue;
          const K::vec3<float> push = Penetration(a, o->GetAabb());
          if (push.x != 0 || push.y != 0 || push.z != 0) {
            e->transform.position = e->transform.position + push;
            a = e->GetAabb();
            any = true;
          }
        }
        if (!any) break;
      }
    }

    K::Array<Entity*> entities_; ///< сущности (владение)
    uint32_t next_id_ = 0;       ///< следующий id
  };

} // namespace Rinegine::Entity