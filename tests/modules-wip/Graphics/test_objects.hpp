/**
 * @file
 * @brief Сюит objects: иерархия Object/Sprite/Object3D/MeshObject/Text/
 * Background, Camera, Scene; отрисовка через Renderer и авто-пересоздание
 * ресурсов при переключении OpenGL↔Vulkan.
 *
 * Требует X-сервер (run_tests.sh поднимает Xvfb). DispatchFixture берётся
 * из test_dispatch.hpp (подключается раньше в том же TU).
 */

RGT_CASE(objects, transform_apply) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Object o;
  o.position = K::vec3<float>(1, 2, 3);
  o.scale = K::vec3<float>(2, 2, 2);
  o.ApplyTransform();
  G::mat4 m = G::GetRenderer().GetMatrix(G::MatrixMode::Model);
  RGT_CHECK(m[3][0] == 1 && m[3][1] == 2 && m[3][2] == 3);
  RGT_CHECK(m[0][0] == 2 && m[1][1] == 2 && m[2][2] == 2);
}

RGT_CASE(objects, sprite_animation) {
  G::Sprite s;
  BYTE red[4] = { 255, 0, 0, 255 };
  BYTE green[4] = { 0, 255, 0, 255 };
  G::TextureDesc d;
  d.width = 1; d.height = 1; d.format = G::TextureFormat::RGBA8;
  d.pixels = red;
  s.AddFrame(d);
  d.pixels = green;
  s.AddFrame(d);
  RGT_CHECK(s.FrameCount() == 2);
  RGT_CHECK(s.frame_index == 0);
  s.fps = 2;
  s.Update(0.5f);
  RGT_CHECK(s.frame_index == 1);
  s.Update(0.5f);
  RGT_CHECK(s.frame_index == 0);
  s.fps = 0;
  s.Update(10.0f);
  RGT_CHECK(s.frame_index == 0); // статичный спрайт не анимируется
}

RGT_CASE(objects, mesh_object_geometry) {
  G::Mesh mesh;
  G::Vertex v;
  v.position = K::vec3<float>(0, 0, 0);
  v.color = K::vec4<float>(1, 1, 1, 1);
  v.texcoord = K::vec2<float>(0, 0);
  mesh.vertices.push_back(v);
  G::MeshObject mo(mesh);
  RGT_CHECK(mo.GetGeometry().vertices.size() == 1);
  G::Mesh other;
  other.vertices.push_back(v);
  other.vertices.push_back(v);
  mo.SetGeometry(other);
  RGT_CHECK(mo.GetGeometry().vertices.size() == 2);
  G::Object* base = &mo; // наследование Object
  RGT_CHECK(base->visible);
}

RGT_CASE(objects, scene_render_triangle) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Ortho;
  scene.camera.position = K::vec3<float>(0, 0, 5);
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  G::Mesh tri;
  G::Vertex vs[3];
  vs[0].position = K::vec3<float>(-1, -1, 0);
  vs[1].position = K::vec3<float>(1, -1, 0);
  vs[2].position = K::vec3<float>(0, 1, 0);
  for (int i = 0; i < 3; ++i) {
    vs[i].color = K::vec4<float>(1, 0, 0, 1);
    vs[i].texcoord = K::vec2<float>(0, 0);
    tri.vertices.push_back(vs[i]);
  }
  G::MeshObject* mo = new G::MeshObject(tri);
  scene.Add(mo);
  RGT_CHECK(scene.Count() == 2);
  RGT_REQUIRE(r.BeginFrame());
  scene.Draw();
  BYTE px[4] = { 0, 0, 0, 0 };
  RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, px));
  r.EndFrame();
  RGT_CHECK(px[0] > 200 && px[1] < 50);
  mo->visible = false;
  RGT_REQUIRE(r.BeginFrame());
  scene.Draw();
  RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, px));
  r.EndFrame();
  RGT_CHECK(px[0] < 50); // невидимый объект не рисуется
}

RGT_CASE(objects, text_render) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Ortho;
  scene.camera.ortho_left = 0; scene.camera.ortho_right = 64;
  scene.camera.ortho_bottom = 0; scene.camera.ortho_top = 64;
  scene.camera.position = K::vec3<float>(0, 0, 5);
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  G::Text* text = new G::Text(K::String("R"));
  text->position = K::vec3<float>(16, 20, 0);
  text->pixel_height = 32;
  text->color = K::vec4<float>(1, 1, 1, 1);
  scene.Add(text);
  RGT_REQUIRE(r.BeginFrame());
  scene.Draw();
  BYTE frame[64 * 64 * 4];
  RGT_REQUIRE(r.ReadPixels(0, 0, 64, 64, frame));
  r.EndFrame();
  size_t lit = 0;
  for (size_t i = 0; i < 64 * 64; ++i)
    if (frame[i * 4] > 100) ++lit;
  RGT_CHECK(lit > 20); // глиф освещает пиксели
}

RGT_CASE(objects, switch_recreates_resources) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Ortho;
  scene.camera.position = K::vec3<float>(0, 0, 5);
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  // спрайт с текстурой 4×4 цвета magenta, size 2×2 — покрывает центр
  BYTE px[4 * 4 * 4];
  for (size_t i = 0; i < 16; ++i) {
    px[i * 4 + 0] = 255; px[i * 4 + 1] = 0; px[i * 4 + 2] = 255; px[i * 4 + 3] = 255;
  }
  G::TextureDesc d;
  d.width = 4; d.height = 4; d.format = G::TextureFormat::RGBA8; d.pixels = px;
  G::Sprite* spr = new G::Sprite();
  spr->size = K::vec2<float>(2, 2);
  spr->AddFrame(d);
  scene.Add(spr);

  auto center = [&](BYTE* out) {
    RGT_REQUIRE(r.BeginFrame());
    scene.Draw();
    RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, out));
    r.EndFrame();
  };
  BYTE gl_px[4] = { 0, 0, 0, 0 };
  center(gl_px);
  RGT_CHECK(gl_px[0] > 200 && gl_px[2] > 200 && gl_px[1] < 50);

  // переключение на Vulkan: текстура пересоздаётся из CPU-копии
  RGT_REQUIRE(scene.SwitchBackend(G::Api::Vulkan));
  RGT_CHECK(r.CurrentApi() == G::Api::Vulkan);
  BYTE vk_px[4] = { 0, 0, 0, 0 };
  center(vk_px);
  RGT_CHECK(vk_px[0] > 200 && vk_px[2] > 200 && vk_px[1] < 50);

  // и обратно на OpenGL
  RGT_REQUIRE(scene.SwitchBackend(G::Api::OpenGL));
  BYTE gl2_px[4] = { 0, 0, 0, 0 };
  center(gl2_px);
  RGT_CHECK(gl2_px[0] > 200 && gl2_px[2] > 200 && gl2_px[1] < 50);
}

RGT_CASE(objects, vk_multidraw_frame_regression) {
  // Регрессия трёх багов Vulkan, найденных объектным слоем:
  //  1) общий UBO кадра — последняя UploadMatrices (орто UI) затирала
  //     матрицы чайника/треугольника при исполнении на GPU;
  //  2) общий vertex-staging — последний draw затирал вершины предыдущих;
  //  3) DrawText оставлял ubo_setTexture=1 — следующий кадр сэмплил атлас.
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  RGT_REQUIRE(r.SwitchBackend(G::Api::Vulkan));
  G::Scene scene;
  scene.camera.mode = G::Camera::Mode::Ortho;
  scene.camera.position = K::vec3<float>(0, 0, 5);
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  G::Mesh tri;
  G::Vertex vs[3];
  vs[0].position = K::vec3<float>(-1, -1, 0);
  vs[1].position = K::vec3<float>(1, -1, 0);
  vs[2].position = K::vec3<float>(0, 1, 0);
  for (int i = 0; i < 3; ++i) {
    vs[i].color = K::vec4<float>(0, 1, 0, 1);
    vs[i].texcoord = K::vec2<float>(0, 0);
    tri.vertices.push_back(vs[i]);
  }
  scene.Add(new G::MeshObject(tri));
  G::Scene ui;
  ui.camera.mode = G::Camera::Mode::Ortho;
  ui.camera.ortho_left = 0; ui.camera.ortho_right = 64;
  ui.camera.ortho_bottom = 0; ui.camera.ortho_top = 64;
  ui.camera.position = K::vec3<float>(0, 0, 5);
  G::Text* label = new G::Text(K::String("VK"));
  label->position = K::vec3<float>(2, 2, 0);
  label->pixel_height = 16;
  ui.Add(label);
  // два кадра подряд: второй ловил утечку состояния текста
  for (int frame = 0; frame < 2; ++frame) {
    RGT_REQUIRE(r.BeginFrame());
    scene.Draw();
    ui.Draw();
    BYTE px[4] = { 0, 0, 0, 0 };
    RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, px));
    r.EndFrame();
    RGT_CHECK(px[1] > 200 && px[0] < 50);
  }
  RGT_REQUIRE(r.SwitchBackend(G::Api::OpenGL));
}

RGT_CASE(objects, scene_remove_clear) {
  G::Scene scene;
  G::Object* a = scene.Add(new G::Object());
  scene.Add(new G::Object());
  RGT_CHECK(scene.Count() == 2);
  scene.Remove(a);
  RGT_CHECK(scene.Count() == 1);
  scene.Clear();
  RGT_CHECK(scene.Count() == 0);
}

RGT_CASE(objects, texture_and_backend_hooks) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  BYTE px[4] = { 10, 20, 30, 255 };
  G::TextureDesc d;
  d.width = 1; d.height = 1; d.format = G::TextureFormat::RGBA8; d.pixels = px;
  G::Object3D o3;
  o3.SetTexture(d);
  o3.OnBackendChanged();
  G::Background bg;
  bg.SetTexture(d);
  bg.OnBackendChanged();
  G::Sprite sp;
  sp.AddFrame(d);
  BYTE px2[4] = { 40, 50, 60, 255 };
  sp.UpdateFramePixels(0, px2);
  sp.OnBackendChanged();
  G::Camera cam;
  cam.position = K::vec3<float>(0, 0, 5);
  cam.Apply();
  G::Scene scene;
  scene.Add(new G::Object());
  scene.OnBackendChanged();
  RGT_CHECK(scene.Count() == 1);
}