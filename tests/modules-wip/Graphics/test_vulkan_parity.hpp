/**
 * @file
 * @brief Сюиты vk_texture/vk_text/vk_buffers: паритет Vulkan с OpenGL —
 * текстуры, текст FreeType, буферный API. Под Xvfb/llvmpipe.
 *
 * Каждый ReadPixels завершает кадр — между проверками кадр рисуется заново.
 * ReadPixels Vulkan: origin сверху-слева (в отличие от GL) — ожидания
 * ниже пересчитаны под эту конвенцию (uv v=0 у нижнего края экрана).
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace VK = Rinegine::Graphics::Vulkan;

/// Квад на весь экран с uv (0,0)-(1,1), белые вершины.
static void VKTexturedQuad() {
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
  VK::DrawPolygons(G::DrawMode::Triangles, v, 6);
}

/// Количество освещённых пикселей (r > 0.5) в кадре 64×64.
static int VKLitPixelCount() {
  BYTE frame[64 * 64 * 4];
  if (!VK::ReadPixels(0, 0, 64, 64, frame)) return -1;
  int count = 0;
  for (int i = 0; i < 64 * 64; ++i)
    if (frame[i * 4] > 128) ++count;
  return count;
}

RGT_CASE(vk_texture, rgba_nearest) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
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
  const G::TextureHandle tex = VK::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  VK::BindTexture(tex, 0);
  VKTexturedQuad();
  RGT_CHECK(VKPixelIs(16, 16, 0, 0, 1)); // texel (0,1) = синий
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VK::BindTexture(tex, 0);
  VKTexturedQuad();
  RGT_CHECK(VKPixelIs(48, 48, 0, 1, 0)); // texel (1,0) = зелёный
  VK::DestroyTexture(tex);
}

RGT_CASE(vk_texture, r8_format) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  const BYTE pixels[4] = { 255, 0, 0, 255 };
  G::TextureDesc desc;
  desc.width = 2;
  desc.height = 2;
  desc.format = G::TextureFormat::R8;
  desc.pixels = pixels;
  desc.linear_filter = false;
  const G::TextureHandle tex = VK::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  VK::BindTexture(tex, 0);
  VKTexturedQuad();
  // R8 сэмплится как (r,0,0,1); (16,16)→тексел (0,1)=0
  RGT_CHECK(VKPixelIs(16, 16, 0, 0, 0));
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VK::BindTexture(tex, 0);
  VKTexturedQuad();
  RGT_CHECK(VKPixelIs(48, 16, 1, 0, 0)); // тексел (1,1)=255
  VK::DestroyTexture(tex);
}

RGT_CASE(vk_texture, subimage_update) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  const BYTE zero[16] = { 0 };
  G::TextureDesc desc;
  desc.width = 2;
  desc.height = 2;
  desc.format = G::TextureFormat::RGBA8;
  desc.pixels = zero;
  desc.linear_filter = false;
  const G::TextureHandle tex = VK::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  VK::BindTexture(tex, 0);
  VKTexturedQuad();
  RGT_CHECK(VKPixelIs(16, 16, 0, 0, 0));
  const BYTE white[4] = { 255, 255, 255, 255 };
  VK::TextureData(tex, 0, 0, 1, 1, white);
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VK::BindTexture(tex, 0);
  VKTexturedQuad();
  RGT_CHECK(VKPixelIs(16, 48, 1, 1, 1)); // тексел (0,0) = row0
  VK::DestroyTexture(tex);
}

RGT_CASE(vk_texture, destroy_unbinds_sampling) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  const BYTE red[4] = { 255, 0, 0, 255 };
  G::TextureDesc desc;
  desc.width = 1;
  desc.height = 1;
  desc.format = G::TextureFormat::RGBA8;
  desc.pixels = red;
  desc.linear_filter = false;
  const G::TextureHandle tex = VK::CreateTexture(desc);
  RGT_REQUIRE(tex != 0);
  VK::BindTexture(tex, 0);
  VK::DestroyTexture(tex);
  VK::BindTexture(tex, 0); // невалидный → setTexture=0
  VKTexturedQuad();
  RGT_CHECK(VKPixelIs(32, 32, 1, 1, 1));
}

RGT_CASE(vk_text, render) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  const char* font_path = FindTestFont();
  RGT_REQUIRE(font_path != nullptr);
  const G::FontHandle font = VK::LoadFont(font_path, 32);
  RGT_REQUIRE(font != 0);
  VK::SetMatrixMode(G::MatrixMode::Projection);
  VK::Ortho(0, 64, 0, 64, -1, 1);
  VK::SetMatrixMode(G::MatrixMode::Model);
  VK::LoadIdentity();
  VK::SetMatrixMode(G::MatrixMode::View);
  VK::LoadIdentity();
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VK::DrawText(K::String("Hello"), 4, 24, 1.0f, K::vec4<float>(1, 1, 1, 1));
  RGT_CHECK(VKLitPixelCount() > 30);
  VK::DestroyFont(font);
}

RGT_CASE(vk_text, utf8_cyrillic) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  const char* font_path = FindTestFont();
  RGT_REQUIRE(font_path != nullptr);
  const G::FontHandle font = VK::LoadFont(font_path, 32);
  RGT_REQUIRE(font != 0);
  VK::SetMatrixMode(G::MatrixMode::Projection);
  VK::Ortho(0, 64, 0, 64, -1, 1);
  VK::SetMatrixMode(G::MatrixMode::Model);
  VK::LoadIdentity();
  VK::SetMatrixMode(G::MatrixMode::View);
  VK::LoadIdentity();
  VK::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  VK::DrawText(K::String("Привет"), 2, 24, 1.0f, K::vec4<float>(1, 1, 1, 1));
  RGT_CHECK(VKLitPixelCount() > 30);
  VK::DestroyFont(font);
}

RGT_CASE(vk_text, invalid_font) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  RGT_CHECK(VK::LoadFont("/nonexistent/font.ttf", 32) == 0);
}

RGT_CASE(vk_buffers, drawarrays) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  G::Vertex v[3];
  v[0].position = K::vec3<float>(-1, -1, 0);
  v[1].position = K::vec3<float>(3, -1, 0);
  v[2].position = K::vec3<float>(-1, 3, 0);
  for (int i = 0; i < 3; ++i) {
    v[i].color = K::vec4<float>(1, 0.5f, 0, 1);
    v[i].texcoord = K::vec2<float>(0, 0);
  }
  const G::BufferHandle buf = VK::CreateBuffer(G::BufferTarget::Vertex);
  RGT_REQUIRE(buf != 0);
  VK::BufferData(buf, v, sizeof(v));
  VK::SetVertexAttributes(buf);
  VK::DrawArrays(G::DrawMode::Triangles, 0, 3);
  RGT_CHECK(VKPixelIs(32, 32, 1, 0.5f, 0));
  VK::DestroyBuffer(buf);
}

RGT_CASE(vk_buffers, drawelements) {
  VKFixture f;
  RGT_REQUIRE(f.ok);
  RGT_REQUIRE(VK::Init(f.params()));
  VKSetupOrtho();
  G::Vertex v[4];
  const K::vec3<float> p[4] = {
    K::vec3<float>(-1, -1, 0), K::vec3<float>(1, -1, 0),
    K::vec3<float>(1, 1, 0), K::vec3<float>(-1, 1, 0)
  };
  for (int i = 0; i < 4; ++i) {
    v[i].position = p[i];
    v[i].color = K::vec4<float>(0, 1, 0, 1);
    v[i].texcoord = K::vec2<float>(0, 0);
  }
  const uint32_t idx[6] = { 0, 1, 2, 0, 2, 3 };
  const G::BufferHandle vb = VK::CreateBuffer(G::BufferTarget::Vertex);
  const G::BufferHandle ib = VK::CreateBuffer(G::BufferTarget::Index);
  RGT_REQUIRE(vb != 0 && ib != 0);
  VK::BufferData(vb, v, sizeof(v));
  VK::BufferData(ib, idx, sizeof(idx));
  VK::SetVertexAttributes(vb);
  VK::BindBuffer(ib);
  VK::DrawElements(G::DrawMode::Triangles, 6);
  RGT_CHECK(VKPixelIs(32, 32, 0, 1, 0));
  VK::DestroyBuffer(vb);
  VK::DestroyBuffer(ib);
}