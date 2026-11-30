/**
 * @file
 * @brief Сюит gui: крепление к краям экрана (GuiLink/GuiMatrix, перенос
 * LINK_GUI_TYPE из 0.2.1), GUI-проход сцены, readback якорей в OpenGL и
 * Vulkan. Требует X-сервер (run_tests.sh поднимает Xvfb).
 * DispatchFixture берётся из test_dispatch.hpp (подключается раньше).
 */

RGT_CASE(gui, matrix_anchors) {
  G::mat4 id = G::GuiMatrix(G::GuiLink::NoLink, 64, 64);
  RGT_CHECK(id[0][0] == 1 && id[1][1] == 1 && id[3][0] == 0);
  RGT_CHECK(G::GuiMatrix(G::GuiLink::LeftTop, 64, 0)[0][0] == 1); // height 0 → identity

  // LeftTop 64×64: x[0,2], y[-2,0] (y вниз)
  G::mat4 lt = G::GuiMatrix(G::GuiLink::LeftTop, 64, 64);
  RGT_CHECK(lt[0][0] == 1 && lt[3][0] == -1);
  RGT_CHECK(lt[1][1] == 1 && lt[3][1] == 1);
  // RightBottom 64×64: x[-2,0], y[0,2]
  G::mat4 rb = G::GuiMatrix(G::GuiLink::RightBottom, 64, 64);
  RGT_CHECK(rb[0][0] == 1 && rb[3][0] == 1);
  RGT_CHECK(rb[1][1] == 1 && rb[3][1] == -1);
  // CenterCenter 128×64 (aspect 2): x[-2,2], y[-1,1]
  G::mat4 cc = G::GuiMatrix(G::GuiLink::CenterCenter, 128, 64);
  RGT_CHECK(cc[0][0] == 0.5f && cc[3][0] == 0);
  RGT_CHECK(cc[1][1] == 1 && cc[3][1] == 0);
  // scale=2: 4 единицы на высоту → m[1][1]=0.5
  G::mat4 s2 = G::GuiMatrix(G::GuiLink::LeftTop, 64, 64, 2.0f);
  RGT_CHECK(s2[1][1] == 0.5f);
  // CenterTop: x центрирован, y[-2,0]
  G::mat4 ct = G::GuiMatrix(G::GuiLink::CenterTop, 64, 64);
  RGT_CHECK(ct[3][0] == 0 && ct[3][1] == 1);
}

RGT_CASE(gui, surface_size) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  r.SetSurfaceSize(128, 96);
  RGT_CHECK(r.Params().width == 128 && r.Params().height == 96);
  r.SetSurfaceSize(64, 64);
  RGT_CHECK(r.Params().width == 64);
}

namespace {
  /// Спрайт 4×4 magenta с заданным якорем и позицией.
  G::Sprite* GuiSprite(G::GuiLink link, float x, float y, float size) {
    static BYTE px[4 * 4 * 4];
    for (size_t i = 0; i < 16; ++i) {
      px[i * 4] = 255; px[i * 4 + 1] = 0; px[i * 4 + 2] = 255; px[i * 4 + 3] = 255;
    }
    G::TextureDesc d;
    d.width = 4; d.height = 4; d.format = G::TextureFormat::RGBA8; d.pixels = px;
    G::Sprite* s = new G::Sprite();
    s->gui_link = link;
    s->position = K::vec3<float>(x, y, 0);
    s->size = K::vec2<float>(size, size);
    s->AddFrame(d);
    return s;
  }
} // namespace

RGT_CASE(gui, center_sprite_gl_vk) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Scene scene;
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  scene.Add(GuiSprite(G::GuiLink::CenterCenter, 0, 0, 0.5f));
  auto center = [&](BYTE* out) {
    RGT_REQUIRE(r.BeginFrame());
    scene.Draw();
    RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, out));
    r.EndFrame();
  };
  BYTE gl_px[4] = { 0, 0, 0, 0 };
  center(gl_px);
  RGT_CHECK(gl_px[0] > 200 && gl_px[2] > 200 && gl_px[1] < 50);
  RGT_REQUIRE(scene.SwitchBackend(G::Api::Vulkan));
  BYTE vk_px[4] = { 0, 0, 0, 0 };
  center(vk_px);
  RGT_CHECK(vk_px[0] > 200 && vk_px[2] > 200 && vk_px[1] < 50);
  RGT_REQUIRE(scene.SwitchBackend(G::Api::OpenGL));
}

RGT_CASE(gui, corner_anchors_readback) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Scene scene;
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  // LeftTop: x[0,0.5], y[-0.5,0] → верхний левый угол (16×16 px)
  scene.Add(GuiSprite(G::GuiLink::LeftTop, 0.25f, -0.25f, 0.5f));
  // RightBottom: x[-0.5,0], y[0,0.5] → нижний правый угол
  scene.Add(GuiSprite(G::GuiLink::RightBottom, -0.25f, 0.25f, 0.5f));
  auto draw_read = [&](int x, int y, BYTE* out) {
    RGT_REQUIRE(r.BeginFrame());
    scene.Draw();
    RGT_REQUIRE(r.ReadPixels(x, y, 1, 1, out));
    r.EndFrame();
  };
  BYTE px[4];
  // OpenGL: origin снизу-слева → верхний левый = (8,56), нижний правый = (56,8)
  draw_read(8, 56, px);
  RGT_CHECK(px[0] > 200 && px[2] > 200);
  draw_read(56, 8, px);
  RGT_CHECK(px[0] > 200 && px[2] > 200);
  draw_read(56, 56, px); // правый верх — пусто
  RGT_CHECK(px[0] < 50);
  // Vulkan: origin сверху-слева → верхний левый = (8,8), нижний правый = (56,56)
  RGT_REQUIRE(scene.SwitchBackend(G::Api::Vulkan));
  draw_read(8, 8, px);
  RGT_CHECK(px[0] > 200 && px[2] > 200);
  draw_read(56, 56, px);
  RGT_CHECK(px[0] > 200 && px[2] > 200);
  draw_read(8, 56, px); // левый низ — пусто
  RGT_CHECK(px[0] < 50);
  RGT_REQUIRE(scene.SwitchBackend(G::Api::OpenGL));
}

RGT_CASE(gui, text_anchor) {
  DispatchFixture f;
  RGT_REQUIRE(f.ok);
  G::Renderer& r = G::GetRenderer();
  G::Scene scene;
  scene.Add(new G::Background(K::vec4<float>(0, 0, 0, 1)));
  G::Text* label = new G::Text(K::String("GUI"));
  label->gui_link = G::GuiLink::CenterTop;
  label->position = K::vec3<float>(-0.3f, -0.1f, 0);
  label->pixel_height = 16;
  label->text_scale = 0.02f;
  label->color = K::vec4<float>(1, 1, 1, 1);
  scene.Add(label);
  RGT_REQUIRE(r.BeginFrame());
  scene.Draw();
  BYTE frame[64 * 64 * 4];
  RGT_REQUIRE(r.ReadPixels(0, 0, 64, 64, frame));
  r.EndFrame();
  // верхняя четверть кадра (GL origin снизу-слева: строки 48..63)
  size_t lit = 0;
  for (size_t y = 48; y < 64; ++y)
    for (size_t x = 0; x < 64; ++x)
      if (frame[(y * 64 + x) * 4] > 100) ++lit;
  RGT_CHECK(lit > 5);
}

RGT_CASE(gui, pass_order_gui_over_3d) {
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
  scene.Add(new G::MeshObject(tri)); // 3D: красный треугольник
  scene.Add(GuiSprite(G::GuiLink::CenterCenter, 0, 0, 0.5f)); // GUI поверх
  RGT_REQUIRE(r.BeginFrame());
  scene.Draw();
  BYTE px[4] = { 0, 0, 0, 0 };
  RGT_REQUIRE(r.ReadPixels(32, 32, 1, 1, px));
  r.EndFrame();
  RGT_CHECK(px[0] > 200 && px[2] > 200 && px[1] < 50); // magenta GUI, не красный
}