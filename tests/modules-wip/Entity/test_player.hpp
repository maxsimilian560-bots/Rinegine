#pragma once
/**
 * @brief Тесты Player: коннект к миру, движение, синхронизация камеры.
 */

ENT_CASE(player, connect) {
  Entity::World w;
  auto* body = w.Add(new Entity::Entity());
  Entity::Player p;
  p.ConnectToWorld(w, body);
  ENT_CHECK(p.IsConnected());
  ENT_CHECK(p.GetBody() == body);
  ENT_CHECK(p.GetCamera() == &w.scene.camera);
  ENT_CHECK(body->type == Entity::EntityType::Player);
}

ENT_CASE(player, move_syncs_camera) {
  Entity::World w;
  auto* body = w.Add(new Entity::Entity());
  Entity::Player p;
  p.eye_height = 1.6f;
  p.ConnectToWorld(w, body);
  p.Move({ 1, 0, 2 });
  ENT_CHECK(Near3(body->transform.position, { 1, 0, 2 }));
  ENT_CHECK(Near(p.GetCamera()->position.x, 1));
  ENT_CHECK(Near(p.GetCamera()->position.y, 1.6f));
  ENT_CHECK(Near(p.GetCamera()->position.z, 2));
}

ENT_CASE(player, setpos) {
  Entity::World w;
  auto* body = w.Add(new Entity::Entity());
  Entity::Player p;
  p.ConnectToWorld(w, body);
  p.SetPos({ 5, 0, 5 });
  ENT_CHECK(Near3(p.GetPos(), { 5, 0, 5 }));
}

ENT_CASE(player, move_with_collision) {
  Entity::World w;
  auto* wall = w.Add(new Entity::Entity());
  wall->bounds.half = { 1, 1, 1 };
  wall->transform.position = { 0, 0, 0 };
  auto* body = w.Add(new Entity::Entity());
  body->bounds.half = { 0.5f, 0.5f, 0.5f };
  Entity::Player p;
  p.ConnectToWorld(w, body);
  p.SetPos({ 3, 0, 0 });
  p.Move({ -2, 0, 0 }); // цель 1.0 → коллизия со стеной
  ENT_CHECK(!w.Collides(body, wall));
}

ENT_CASE(player, disconnect) {
  Entity::World w;
  auto* body = w.Add(new Entity::Entity());
  Entity::Player p;
  p.ConnectToWorld(w, body);
  p.Disconnect();
  ENT_CHECK(!p.IsConnected());
}

ENT_CASE(player, free_camera) {
  Entity::Player p;
  Graphics::Camera cam;
  // Без мира Move двигает камеру напрямую (через GetCamera nullptr — no-op).
  p.Move({ 1, 1, 1 });
  ENT_CHECK(!p.IsConnected());
  ENT_CHECK(Near3(p.GetPos(), { 0, 0, 0 }));
}