/**
 * @file
 * @brief Сюиты texture/text: текстуры OpenGL (RGBA8/R8, subimage, destroy)
 * и текст через FreeType (атлас R8, UTF-8, оба профиля).
 *
 * Текст проверяется сканированием освещённых пикселей (устойчиво к метрикам
 * конкретного шрифта). Нужен системный TTF (пакет ttf-dejavu).
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace GL = Rinegine::Graphics::OpenGL;

/// Квад на весь экран с uv (0,0)-(1,1), цвет вершин белый.
static void DrawTexturedQuad() {
  G::Vertex v[6];
  const K::vec3<float> p[4] = {
    K::vec3<float>(-1, -1, 0), K::vec3<float>(1, -1, 0),
    K::vec3<float>(1, 1, 0), K::vec3<float>(-1, 1, 0)
  };
  const K::vec2<float> uv[4] = {
    K::vec2<float>(0, 0), K::vec2<float>(1, 0),
    K::vec2<float>(1, 1), K::vec2<float>(0, 1)
  };
  const int idx[6] = { 0, 1, 2, 0, 2, 3 };
  for (int i = 0; i < 6; ++i) {
    v[i].position = p[idx[i]];
    v[i].texcoord = uv[idx[i]];
    v[i].color = K::vec4<float>(1, 1, 1, 1);
  }
  GL::DrawPolygons(G::DrawMode::Triangles, v, 6);
}

RGT_CASE(texture, rgba_nearest) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  // 2×2: красный/зелёный/синий/белый
  const BYTE pixels[16] = {
    255, 0, 0, 255,   0, 255, 0, 255,
    0, 0, 255, 255,   255, 255, 255, 255
  };
  G::TextureDesc desc;
  desc.width = 2;
  desc.height = 2;
  desc.format = G::TextureFormat::RGBA8;
  desc.pixels = pixels;
  desc.linear_filter = false;
  const G::TextureHandle tex = GL::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  GL::BindTexture(tex, 0);
  DrawTexturedQuad();
  // пиксель (16,16) → uv (0.25,0.25) → тексел (0,0) = красный
  RGT_CHECK(PixelIs(16, 16, 1, 0, 0));
  // пиксель (48,48) → uv (0.75,0.75) → тексел (1,1) = белый
  RGT_CHECK(PixelIs(48, 48, 1, 1, 1));
  GL::DestroyTexture(tex);
}

RGT_CASE(texture, r8_format) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  const BYTE pixels[4] = { 255, 0, 0, 255 };
  G::TextureDesc desc;
  desc.width = 2;
  desc.height = 2;
  desc.format = G::TextureFormat::R8;
  desc.pixels = pixels;
  desc.linear_filter = false;
  const G::TextureHandle tex = GL::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  GL::BindTexture(tex, 0);
  DrawTexturedQuad();
  // R8 сэмплится как (r,0,0,1): белый цвет вершин × тексел
  RGT_CHECK(PixelIs(16, 16, 1, 0, 0));
  RGT_CHECK(PixelIs(48, 16, 0, 0, 0));
  GL::DestroyTexture(tex);
}

RGT_CASE(texture, subimage_update) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  const BYTE zero[16] = { 0 };
  G::TextureDesc desc;
  desc.width = 2;
  desc.height = 2;
  desc.format = G::TextureFormat::RGBA8;
  desc.pixels = zero;
  desc.linear_filter = false;
  const G::TextureHandle tex = GL::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  GL::BindTexture(tex, 0);
  DrawTexturedQuad();
  RGT_CHECK(PixelIs(16, 16, 0, 0, 0));
  // обновить тексел (0,0) белым
  const BYTE white[4] = { 255, 255, 255, 255 };
  GL::TextureData(tex, 0, 0, 1, 1, white);
  GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  DrawTexturedQuad();
  RGT_CHECK(PixelIs(16, 16, 1, 1, 1));
  GL::DestroyTexture(tex);
}

RGT_CASE(texture, destroy_unbinds_sampling) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  SetupOrtho();
  const BYTE red[4] = { 255, 0, 0, 255 };
  G::TextureDesc desc;
  desc.width = 1;
  desc.height = 1;
  desc.format = G::TextureFormat::RGBA8;
  desc.pixels = red;
  desc.linear_filter = false;
  const G::TextureHandle tex = GL::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  GL::BindTexture(tex, 0);
  GL::DestroyTexture(tex);
  GL::BindTexture(tex, 0); // невалидный → setTexture=0
  DrawTexturedQuad();
  RGT_CHECK(PixelIs(32, 32, 1, 1, 1)); // цвет вершин без модуляции
}

/// Поиск системного TTF для тестов текста (ttf-dejavu или liberation).
static const char* FindTestFont() {
  const char* candidates[] = {
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/TTF/LiberationSans-Regular.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf",
  };
  for (const char* p : candidates)
    if (K::RG_IsFile(K::String(p))) return p;
  return nullptr;
}

/// Количество освещённых пикселей (r > 0.5) во всём кадре 64×64.
static int LitPixelCount() {
  float px[64 * 64 * 3];
  glReadPixels(0, 0, 64, 64, GL_RGB, GL_FLOAT, px);
  int count = 0;
  for (int i = 0; i < 64 * 64; ++i)
    if (px[i * 3] > 0.5f) ++count;
  return count;
}

/// Настроить пиксельную ortho-проекцию (0..64 по обеим осям).
static void SetupPixelOrtho() {
  GL::SetMatrixMode(G::MatrixMode::Projection);
  GL::Ortho(0, 64, 0, 64, -1, 1);
  GL::SetMatrixMode(G::MatrixMode::Model);
  GL::LoadIdentity();
  GL::SetMatrixMode(G::MatrixMode::View);
  GL::LoadIdentity();
  GL::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
}

RGT_CASE(text, render_330) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  const char* font_path = FindTestFont();
  RGT_REQUIRE(font_path != nullptr); // установи ttf-dejavu
  const G::FontHandle font = GL::LoadFont(font_path, 32);
  RGT_REQUIRE(font != 0);
  SetupPixelOrtho();
  GL::DrawText(K::String("Hello"), 4, 24, 1.0f, K::vec4<float>(1, 1, 1, 1));
  const int lit = LitPixelCount();
  RGT_CHECK(lit > 30); // глифы действительно отрисованы
  RGT_CHECK(PixelIs(0, 0, 0, 0, 0)); // фон не затронут
  GL::DestroyFont(font);
}

RGT_CASE(text, render_200) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(200)));
  const char* font_path = FindTestFont();
  RGT_REQUIRE(font_path != nullptr);
  const G::FontHandle font = GL::LoadFont(font_path, 32);
  RGT_REQUIRE(font != 0);
  SetupPixelOrtho();
  GL::DrawText(K::String("Hello"), 4, 24, 1.0f, K::vec4<float>(1, 1, 1, 1));
  RGT_CHECK(LitPixelCount() > 30);
  GL::DestroyFont(font);
}

RGT_CASE(text, utf8_cyrillic) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  const char* font_path = FindTestFont();
  RGT_REQUIRE(font_path != nullptr);
  const G::FontHandle font = GL::LoadFont(font_path, 32);
  RGT_REQUIRE(font != 0);
  SetupPixelOrtho();
  GL::DrawText(K::String("Привет"), 2, 24, 1.0f, K::vec4<float>(1, 1, 1, 1));
  RGT_CHECK(LitPixelCount() > 30);
  GL::DestroyFont(font);
}

RGT_CASE(text, scale_changes_coverage) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  const char* font_path = FindTestFont();
  RGT_REQUIRE(font_path != nullptr);
  const G::FontHandle font = GL::LoadFont(font_path, 16);
  RGT_REQUIRE(font != 0);
  SetupPixelOrtho();
  GL::DrawText(K::String("X"), 8, 24, 1.0f, K::vec4<float>(1, 1, 1, 1));
  const int small = LitPixelCount();
  SetupPixelOrtho();
  GL::DrawText(K::String("X"), 8, 24, 2.0f, K::vec4<float>(1, 1, 1, 1));
  const int big = LitPixelCount();
  RGT_CHECK(small > 5);
  RGT_CHECK(big > small * 2);
  GL::DestroyFont(font);
}

RGT_CASE(text, invalid_font_path) {
  GLFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(GL::Init(f.params(330)));
  RGT_CHECK(GL::LoadFont("/nonexistent/font.ttf", 32) == 0);
}