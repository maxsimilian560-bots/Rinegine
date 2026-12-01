#pragma once
/**
 * @file
 * @brief Player — контроллер сущности + камера (порт RG_Player, без voxel).
 *
 * Player связывает сущность-тело с миром и камерой Graphics::Scene:
 * move/set_pos двигают тело через World (с коллизиями), update
 * синхронизирует камеру с позицией тела (+ высота глаз). Коннект к миру
 * даёт управление телом; без мира — свободная камера.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "world.hpp"

namespace Rinegine::Entity {

  /// Контроллер игрока.
  class Player {
  public:
    float eye_height = 1.6f; ///< высота камеры над телом

    Player() = default;

    /// Подключить к миру: тело управляется миром, камера — сцены.
    void ConnectToWorld(World& w, Entity* body) {
      world = &w;
      this->body = body;
      camera = &w.scene.camera;
      if (body) body->type = EntityType::Player;
      Update();
    }

    /// Отключить от мира.
    void Disconnect() {
      world = nullptr;
      body = nullptr;
      camera = nullptr;
    }

    /// Подключён ли к миру.
    bool IsConnected() const { return world != nullptr && body != nullptr; }

    /// Переместить тело (с коллизиями) и обновить камеру.
    void Move(K::vec3<float> delta) {
      if (IsConnected()) { world->Move(body, delta); Update(); }
      else if (camera) { camera->position = camera->position + delta; }
    }

    /// Установить позицию тела (с коллизиями) и обновить камеру.
    void SetPos(K::vec3<float> pos) {
      if (IsConnected()) { world->SetPos(body, pos); Update(); }
      else if (camera) { camera->position = pos; }
    }

    /// Позиция тела (или камеры без мира).
    K::vec3<float> GetPos() const {
      if (body) return body->transform.position;
      if (camera) return camera->position;
      return K::vec3<float>{ 0, 0, 0 };
    }

    /// Синхронизировать камеру с телом.
    void Update() {
      if (!camera) return;
      if (body) {
        camera->position = body->transform.position;
        camera->position.y += eye_height;
      }
    }

    /// Тело игрока.
    Entity* GetBody() const { return body; }
    /// Камера.
    Graphics::Camera* GetCamera() const { return camera; }

  private:
    World* world = nullptr;          ///< мир (не владеет)
    Entity* body = nullptr;          ///< тело (владеет мир)
    Graphics::Camera* camera = nullptr; ///< камера сцены (не владеет)
  };

} // namespace Rinegine::Entity