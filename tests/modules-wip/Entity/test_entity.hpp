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
  e.transform.position = { 2, 3, 4 };
  e.Update(0.016f); // disabled: must not crash nor move the entity
  ENT_CHECK(e.transform.position.x == 2);
  ENT_CHECK(e.transform.position.y == 3);
  ENT_CHECK(e.transform.position.z == 4);
}

ENT_CASE(component, base_polymorphism) {
  // Базовый Component: виртуальные Update/Sync, расширяемость (ИИ/логика).
  struct Logic : Entity::Component {
    int updates = 0;
    K::vec3<float> synced{ 0, 0, 0 };
    void Update(float) override { ++updates; }
    void Sync(const Entity::Transform& t) override { synced = t.position; }
  };
  Logic logic;
  Entity::Component* base = &logic; // полиморфизм через базовый интерфейс
  base->Update(0.016f);
  Entity::Transform t;
  t.position = { 5, 6, 7 };
  base->Sync(t);
  ENT_CHECK(logic.updates == 1);
  ENT_CHECK(Near3(logic.synced, { 5, 6, 7 }));
  // Entity владеет компонентами (heap): Update проходит по всем.
  Entity::Entity e;
  e.AddComponent(new Logic());
  e.Update(0.016f);
  ENT_CHECK(e.ComponentCount() == 1);
}

ENT_CASE(component, attach_after_default) {
  Entity::GraphicsComponent gc; // default: no object
  ENT_CHECK(gc.GetObject() == nullptr);
  auto* obj = new Graphics::Object();
  gc.Attach(obj);
  ENT_CHECK(gc.GetObject() == obj);
  Entity::Transform t; t.position = { 1, 2, 3 };
  gc.Sync(t);
  ENT_CHECK(Near3(obj->position, { 1, 2, 3 }));
  delete obj;

  Entity::SoundComponent sc;
  ENT_CHECK(sc.GetSound() == nullptr);
  auto* snd = new Sound::SoundEntity();
  sc.Attach(snd);
  ENT_CHECK(sc.GetSound() == snd);
  delete snd;
}

ENT_CASE(entity, get_aabb) {
  Entity::Entity e;
  e.transform.position = { 10, 0, 0 };
  e.transform.scale = { 2, 1, 1 };
  e.bounds.half = { 1, 1, 1 };
  const Entity::Aabb a = e.GetAabb();
  ENT_CHECK(Near3(a.min, { 8, -1, -1 }));
  ENT_CHECK(Near3(a.max, { 12, 1, 1 }));
}

ENT_CASE(entity, get_component_index) {
  Entity::Entity e;
  auto* gc = e.AddComponent(new Entity::GraphicsComponent());
  auto* sc = e.AddComponent(new Entity::SoundComponent());
  ENT_CHECK(e.ComponentCount() == 2);
  ENT_CHECK(e.GetComponent(0) == gc);
  ENT_CHECK(e.GetComponent(1) == sc);
  ENT_CHECK(e.AddComponent(nullptr) == nullptr); // null not stored
  ENT_CHECK(e.ComponentCount() == 2);
}