#pragma once
/**
 * @brief Тесты World: управление сущностями, коллизии, обновление.
 */

ENT_CASE(world, add_remove) {
  Entity::World w;
  auto* a = w.Add(new Entity::Entity());
  auto* b = w.Add(new Entity::Entity());
  ENT_CHECK(w.Count() == 2);
  ENT_CHECK(a->id != b->id);
  w.Remove(a);
  ENT_CHECK(w.Count() == 1);
  ENT_CHECK(w.At(0) == b);
}

ENT_CASE(world, clear) {
  Entity::World w;
  w.Add(new Entity::Entity());
  w.Add(new Entity::Entity());
  w.Clear();
  ENT_CHECK(w.Count() == 0);
}

ENT_CASE(world, graphics_registered) {
  Entity::World w;
  auto* e = new Entity::Entity();
  auto* obj = new Graphics::Object();
  e->AddComponent(new Entity::GraphicsComponent(obj));
  w.Add(e);
  ENT_CHECK(w.scene.Count() == 1);
  ENT_CHECK(w.scene.At(0) == obj);
  w.Remove(e);
  ENT_CHECK(w.scene.Count() == 0);
}

ENT_CASE(world, collides) {
  Entity::World w;
  auto* a = w.Add(new Entity::Entity());
  auto* b = w.Add(new Entity::Entity());
  a->bounds.half = { 1, 1, 1 };
  b->bounds.half = { 1, 1, 1 };
  a->transform.position = { 0, 0, 0 };
  b->transform.position = { 1.5f, 0, 0 };
  ENT_CHECK(w.Collides(a, b));
  b->transform.position = { 5, 0, 0 };
  ENT_CHECK(!w.Collides(a, b));
}

ENT_CASE(world, setpos_resolves) {
  Entity::World w;
  auto* a = w.Add(new Entity::Entity());
  auto* b = w.Add(new Entity::Entity());
  a->bounds.half = { 1, 1, 1 };
  b->bounds.half = { 1, 1, 1 };
  a->transform.position = { 0, 0, 0 };
  w.SetPos(b, { 1.5f, 0, 0 });
  // После разрешения коллизии b вытолкнута — пересечения нет.
  ENT_CHECK(!w.Collides(a, b));
  ENT_CHECK(b->transform.position.x >= 1.9f);
}

ENT_CASE(world, move_resolves) {
  Entity::World w;
  auto* a = w.Add(new Entity::Entity());
  auto* b = w.Add(new Entity::Entity());
  a->bounds.half = { 1, 1, 1 };
  b->bounds.half = { 1, 1, 1 };
  a->transform.position = { 0, 0, 0 };
  b->transform.position = { 5, 0, 0 };
  w.Move(b, { -3.5f, 0, 0 }); // цель 1.5 → выталкивание
  ENT_CHECK(!w.Collides(a, b));
}

ENT_CASE(world, nonsolid_passes) {
  Entity::World w;
  auto* a = w.Add(new Entity::Entity());
  auto* b = w.Add(new Entity::Entity());
  a->bounds.half = { 1, 1, 1 };
  b->bounds.half = { 1, 1, 1 };
  b->solid = false;
  a->transform.position = { 0, 0, 0 };
  w.SetPos(b, { 0.5f, 0, 0 });
  ENT_CHECK(w.Collides(a, b)); // b не выталкивается (не solid)
}

ENT_CASE(world, update_syncs) {
  Entity::World w;
  auto* e = new Entity::Entity();
  auto* obj = new Graphics::Object();
  e->AddComponent(new Entity::GraphicsComponent(obj));
  w.Add(e);
  e->transform.position = { 3, 4, 5 };
  w.Update(0.016f);
  ENT_CHECK(Near3(obj->position, { 3, 4, 5 }));
}