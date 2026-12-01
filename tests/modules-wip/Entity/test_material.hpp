#pragma once
/**
 * @brief Тесты Material.
 */

ENT_CASE(material, defaults) {
  Entity::Material m;
  ENT_CHECK(m.GetShader() == 0);
  ENT_CHECK(Near(m.tint.x, 1));
  ENT_CHECK(Near(m.roughness, 1));
}

ENT_CASE(material, set_shader_tint) {
  Entity::Material m;
  m.SetShader(42);
  m.SetTint({ 1, 0, 0, 1 });
  ENT_CHECK(m.GetShader() == 42);
  ENT_CHECK(Near(m.GetTint().x, 1));
  ENT_CHECK(Near(m.GetTint().y, 0));
}

ENT_CASE(material, apply_to_object) {
  Entity::Material m;
  m.SetTint({ 0.2f, 0.4f, 0.6f, 1 });
  Graphics::Object obj;
  m.Apply(&obj);
  ENT_CHECK(Near(obj.color.x, 0.2f));
  ENT_CHECK(Near(obj.color.y, 0.4f));
  ENT_CHECK(Near(obj.color.z, 0.6f));
}

ENT_CASE(material, ctor_shader) {
  Entity::Material m(7);
  ENT_CHECK(m.GetShader() == 7);
}