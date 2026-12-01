#pragma once
/**
 * @brief Тесты Transform/AABB/компонентов/Entity.
 */

ENT_CASE(transform, defaults) {
  Entity::Transform t;
  ENT_CHECK(Near3(t.position, { 0, 0, 0 }));
  ENT_CHECK(Near3(t.scale, { 1, 1, 1 }));
}

ENT_CASE(transform, aabb_from) {
  Entity::Transform t;
  t.position = { 1, 2, 3 };
  t.scale = { 2, 2, 2 };
  Entity::Bounds b;
  b.half = { 0.5f, 0.5f, 0.5f };
  const Entity::Aabb a = Entity::Aabb::From(t, b);
  ENT_CHECK(Near3(a.min, { 0, 1, 2 }));
  ENT_CHECK(Near3(a.max, { 2, 3, 4 }));
}

ENT_CASE(transform, aabb_overlap) {
  Entity::Aabb a{ { 0, 0, 0 }, { 2, 2, 2 } };
  Entity::Aabb b{ { 1, 1, 1 }, { 3, 3, 3 } };
  Entity::Aabb c{ { 5, 5, 5 }, { 6, 6, 6 } };
  ENT_CHECK(a.Overlaps(b));
  ENT_CHECK(!a.Overlaps(c));
}

ENT_CASE(transform, penetration_axis) {
  Entity::Aabb a{ { 0, 0, 0 }, { 2, 2, 2 } };
  Entity::Aabb b{ { 1.5f, 0, 0 }, { 3.5f, 2, 2 } };
  const K::vec3<float> p = Entity::Penetration(a, b);
  // Минимальное проникновение по X (0.5) — толкнуть a в -X.
  ENT_CHECK(Near(p.x, -0.5f));
  ENT_CHECK(Near(p.y, 0));
  ENT_CHECK(Near(p.z, 0));
}

ENT_CASE(transform, penetration_none) {
  Entity::Aabb a{ { 0, 0, 0 }, { 1, 1, 1 } };
  Entity::Aabb b{ { 5, 5, 5 }, { 6, 6, 6 } };
  const K::vec3<float> p = Entity::Penetration(a, b);
  ENT_CHECK(Near3(p, { 0, 0, 0 }));
}

ENT_CASE(component, graphics_sync) {
  auto* obj = new Graphics::Object();
  Entity::GraphicsComponent gc(obj);
  Entity::Transform t;
  t.position = { 4, 5, 6 };
  t.rotation = { 10, 20, 30 };
  t.scale = { 2, 3, 4 };
  gc.Sync(t);
  ENT_CHECK(Near3(obj->position, { 4, 5, 6 }));
  ENT_CHECK(Near3(obj->rotation, { 10, 20, 30 }));
  ENT_CHECK(Near3(obj->scale, { 2, 3, 4 }));
  delete obj;
}

ENT_CASE(component, sound_sync) {
  auto* snd = new Sound::SoundEntity();
  Entity::SoundComponent sc(snd);
  Entity::Transform t;
  t.position = { 7, 8, 9 };
  sc.Sync(t);
  ENT_CHECK(Near3(snd->position, { 7, 8, 9 }));
  delete snd;
}

ENT_CASE(entity, components_owned) {
  Entity::Entity e;
  e.name = "test";
  auto* obj = new Graphics::Object();
  auto* snd = new Sound::SoundEntity();
  e.AddComponent(new Entity::GraphicsComponent(obj));
  e.AddComponent(new Entity::SoundComponent(snd));
  ENT_CHECK(e.ComponentCount() == 2);
  ENT_CHECK(e.GetGraphics() != nullptr);
  ENT_CHECK(e.GetSound() != nullptr);
  ENT_CHECK(e.GetGraphics()->GetObject() == obj);
  e.transform.position = { 1, 1, 1 };
  e.SyncComponents();
  ENT_CHECK(Near3(obj->position, { 1, 1, 1 }));
  ENT_CHECK(Near3(snd->position, { 1, 1, 1 }));
  delete obj;
  delete snd;
}

ENT_CASE(entity, update_disabled) {
  Entity::Entity e;
  e.enabled = false;
  e.Update(0.016f); // не должен падать
  ENT_CHECK(true);
}