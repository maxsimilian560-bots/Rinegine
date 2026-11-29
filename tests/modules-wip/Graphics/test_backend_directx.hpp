/**
 * @file
 * @brief Сюит directx: универсальный API DirectX на Linux (заглушка).
 *
 * Реальная реализация D3D11 compile-тестируется MinGW (mingw_check.sh);
 * runtime-проверка возможна только на Windows. Здесь проверяется, что
 * имена контракта присутствуют и заглушка ведёт себя предсказуемо.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;
namespace DX = Rinegine::Graphics::DirectX;

RGT_CASE(directx, stub_init) {
  G::BackendInitParams p;
  p.width = 64;
  p.height = 64;
  RGT_CHECK(!DX::Init(p)); // на Linux бэкенд недоступен
  RGT_CHECK(!DX::IsInit());
  const G::BackendInfo info = DX::GetInfo();
  RGT_CHECK(info.api_version == 0);
}

RGT_CASE(directx, stub_handles) {
  RGT_CHECK(DX::CreateShader(DX::DefaultShaderSource()) == 0);
  G::Mesh mesh;
  DX::DrawMesh(mesh); // no-op, не падает
  DX::DrawPolygons(G::DrawMode::Triangles, nullptr, 0);
  DX::Clear(G::ClearBits::Color | G::ClearBits::Depth, K::vec4<float>(0, 0, 0, 1));
  DX::Present();
  BYTE px[4];
  RGT_CHECK(!DX::ReadPixels(0, 0, 1, 1, px));
}

RGT_CASE(directx, stub_matrix_slots) {
  DX::SetMatrixMode(G::MatrixMode::Model);
  DX::LoadIdentity();
  DX::Translatef(1, 2, 3);
  // заглушка не хранит состояние — GetMatrix возвращает единичную
  const G::mat4 m = DX::GetMatrix(G::MatrixMode::Model);
  RGT_CHECK(m == G::mat4());
}