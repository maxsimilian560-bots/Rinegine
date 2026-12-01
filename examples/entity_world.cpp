/**
 * @file
 * @brief Пример Entity: мир сущностей, объединяющих графику и звук.
 *
 * Демонстрирует модуль Entity (интегратор Graphics+Sound): World владеет
 * сущностями, у каждой — GraphicsComponent (визуал) и SoundComponent
 * (звук); Player двигает тело с AABB-коллизиями и синхронизирует камеру.
 * Headless: без GPU-отрисовки и без звуковой карты (offline-микшер).
 *
 * Сборка (из корня фреймворка, через rgctl):
 *   rgctl -f linux-wkernel.rgset && rgctl -f linux-wgraphics.rgset
 *   rgctl -f linux-wsound.rgset && rgctl -f linux-wentity.rgset
 *   rgctl -f entity_world.rgset
 * Запуск: ./entity_world
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>
#include <Rinegine/WIP/Entity>
#include "sound_common.hpp"

namespace K = Rinegine::Kernel;
namespace E = Rinegine::Entity;
namespace G = Rinegine::Graphics;
namespace S = Rinegine::Sound;

int K::rg_main() {
  K::Debug::no_close();
  K::Debug::open_shell(false);

  rg_cout << "=== Entity world example (graphics + sound) ===\n";

  // Мир: графика + звук.
  E::World world;

  // Статичная стена (графика + звук), коллизия.
  auto* wall = new E::Entity();
  wall->name = "wall";
  wall->type = E::EntityType::Static;
  wall->bounds.half = { 1, 1, 1 };
  wall->transform.position = { 0, 0, 0 };
  wall->AddComponent(new E::GraphicsComponent(new G::Object()));
  world.Add(wall);

  // Звуковой источник (сущность со звуком).
  static S::AudioClip clip = sound_common::MakeSine(48000, 440.0f, 4800, 0.5f);
  auto* emitter = new E::Entity();
  emitter->name = "emitter";
  emitter->bounds.half = { 0.25f, 0.25f, 0.25f };
  emitter->transform.position = { 5, 0, 0 };
  emitter->solid = false;
  auto* gs = new S::GameSound(&clip);
  gs->spatial = true;
  emitter->AddComponent(new E::SoundComponent(gs));
  emitter->AddComponent(new E::GraphicsComponent(new G::Object()));
  world.Add(emitter);

  // Игрок: тело + камера.
  auto* body = new E::Entity();
  body->name = "player";
  body->bounds.half = { 0.5f, 0.5f, 0.5f };
  body->transform.position = { 4, 0, 0 };
  body->AddComponent(new E::GraphicsComponent(new G::Object()));
  world.Add(body);

  E::Player player;
  player.eye_height = 1.6f;
  player.ConnectToWorld(world, body);

  rg_cout << "entities: " << K::to_string(world.Count()).c_str() << "\n";
  rg_cout << "graphics objects: " << K::to_string(world.scene.Count()).c_str() << "\n";
  rg_cout << "sound entities: " << K::to_string(world.audio.Count()).c_str() << "\n";

  // Движение игрока к стене — коллизия должна остановить.
  player.SetPos({ 3, 0, 0 });
  player.Move({ -2.5f, 0, 0 }); // цель 0.5 → выталкивание от стены
  world.Update(0.016f);

  const K::vec3<float> ppos = player.GetPos();
  rg_cout << "player pos after move: (" << K::to_string(ppos.x).c_str() << ", "
          << K::to_string(ppos.y).c_str() << ", " << K::to_string(ppos.z).c_str() << ")\n";
  rg_cout << "camera pos: (" << K::to_string(player.GetCamera()->position.x).c_str()
          << ", " << K::to_string(player.GetCamera()->position.y).c_str() << ", "
          << K::to_string(player.GetCamera()->position.z).c_str() << ")\n";
  rg_cout << "player/wall collision resolved: "
          << (world.Collides(body, wall) ? "NO" : "yes") << "\n";

  // Звук синхронизирован с позицией сущности.
  rg_cout << "emitter sound pos: (" << K::to_string(gs->position.x).c_str() << ", "
          << K::to_string(gs->position.y).c_str() << ", "
          << K::to_string(gs->position.z).c_str() << ")\n";

  // Offline-микшер: несколько периодов без звуковой карты.
  float buf[256 * 2];
  for (int i = 0; i < 4; ++i) { world.audio.Update(0.016f); world.audio.Mix(buf, 256); }
  rg_cout << "offline mix: 4 periods OK\n";

  rg_cout << "=== done ===\n";
  return 0;
}