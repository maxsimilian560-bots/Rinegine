/**
 * @file
 * @brief Сюит math_transform: translate/rotate/scale, perspective/ortho/
 * frustum (обе конвенции глубины), lookAt.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;

RGT_CASE(math_transform, translation) {
  const G::mat4 t = G::translation(K::vec3<float>(1, 2, 3));
  const K::vec4<float> p = t * K::vec4<float>(0, 0, 0, 1);
  RGT_CHECK(Tests::Near4(p, K::vec4<float>(1, 2, 3, 1)));
  const G::mat4 m = G::scaling(K::vec3<float>(2, 2, 2));
  RGT_CHECK(Tests::NearM(G::translate(m, K::vec3<float>(1, 0, 0)),
    m * G::translation(K::vec3<float>(1, 0, 0))));
}

RGT_CASE(math_transform, scaling) {
  const G::mat4 s = G::scaling(K::vec3<float>(2, 3, 4));
  RGT_CHECK(Tests::Near4(s * K::vec4<float>(1, 1, 1, 1), K::vec4<float>(2, 3, 4, 1)));
  const G::mat4 m = G::translation(K::vec3<float>(5, 5, 5));
  RGT_CHECK(Tests::NearM(G::scale(m, K::vec3<float>(2, 2, 2)),
    m * G::scaling(K::vec3<float>(2, 2, 2))));
}

RGT_CASE(math_transform, rotation) {
  const float half_pi = G::radians(90.0f);
  const G::mat4 rz = G::rotation(half_pi, K::vec3<float>(0, 0, 1));
  // поворот на 90° вокруг Z: X → Y
  RGT_CHECK(Tests::Near4(rz * K::vec4<float>(1, 0, 0, 1), K::vec4<float>(0, 1, 0, 1)));
  const G::mat4 rx = G::rotation(half_pi, K::vec3<float>(1, 0, 0));
  RGT_CHECK(Tests::Near4(rx * K::vec4<float>(0, 1, 0, 1), K::vec4<float>(0, 0, 1, 1)));
  // ось нормализуется внутри
  const G::mat4 rz2 = G::rotation(half_pi, K::vec3<float>(0, 0, 7));
  RGT_CHECK(Tests::NearM(rz, rz2));
  // нулевая ось → единичная
  RGT_CHECK(G::rotation(1.0f, K::vec3<float>(0, 0, 0)) == G::mat4());
  // поворот на 360° ≈ единичная
  RGT_CHECK(Tests::NearM(G::rotation(G::radians(360.0f), K::vec3<float>(1, 1, 1)),
    G::mat4()));
  // rotate(m,...) == m * R
  const G::mat4 m = G::translation(K::vec3<float>(1, 2, 3));
  RGT_CHECK(Tests::NearM(G::rotate(m, 0.7f, K::vec3<float>(0, 1, 0)),
    m * G::rotation(0.7f, K::vec3<float>(0, 1, 0))));
}

RGT_CASE(math_transform, perspective_gl) {
  const float zn = 0.5f, zf = 100.0f;
  const G::mat4 p = G::perspective(G::radians(90.0f), 1.0f, zn, zf);
  RGT_CHECK(p.m[2][3] == -1.0f);
  // точка на ближней плоскости → z_clip/w = -1
  const K::vec4<float> near_pt = p * K::vec4<float>(0, 0, -zn, 1);
  RGT_CHECK(Tests::Near(near_pt.z / near_pt.w, -1.0f));
  // точка на дальней плоскости → +1
  const K::vec4<float> far_pt = p * K::vec4<float>(0, 0, -zf, 1);
  RGT_CHECK(Tests::Near(far_pt.z / far_pt.w, 1.0f));
  // fovy 90°, aspect 1: точка (1,0,-1) попадает на край экрана x=1
  const K::vec4<float> edge = p * K::vec4<float>(1, 0, -1, 1);
  RGT_CHECK(Tests::Near(edge.x / edge.w, 1.0f));
}

RGT_CASE(math_transform, perspective_zo) {
  const float zn = 0.5f, zf = 100.0f;
  const G::mat4 p = G::perspectiveZO(G::radians(90.0f), 1.0f, zn, zf);
  const K::vec4<float> near_pt = p * K::vec4<float>(0, 0, -zn, 1);
  RGT_CHECK(Tests::Near(near_pt.z / near_pt.w, 0.0f));
  const K::vec4<float> far_pt = p * K::vec4<float>(0, 0, -zf, 1);
  RGT_CHECK(Tests::Near(far_pt.z / far_pt.w, 1.0f));
  RGT_CHECK(p.m[2][3] == -1.0f);
}

RGT_CASE(math_transform, ortho) {
  const G::mat4 o = G::ortho(-2, 2, -2, 2, 1, 10);
  // углы видимого объёма → ±1
  RGT_CHECK(Tests::Near4(o * K::vec4<float>(2, 2, -1, 1), K::vec4<float>(1, 1, -1, 1)));
  RGT_CHECK(Tests::Near4(o * K::vec4<float>(-2, -2, -10, 1), K::vec4<float>(-1, -1, 1, 1)));
  const G::mat4 oz = G::orthoZO(-2, 2, -2, 2, 1, 10);
  const K::vec4<float> n = oz * K::vec4<float>(0, 0, -1, 1);
  const K::vec4<float> f = oz * K::vec4<float>(0, 0, -10, 1);
  RGT_CHECK(Tests::Near(n.z, 0.0f) && Tests::Near(f.z, 1.0f));
}

RGT_CASE(math_transform, frustum) {
  const float zn = 1.0f, zf = 10.0f;
  const G::mat4 f = G::frustum(-1, 1, -1, 1, zn, zf);
  const K::vec4<float> near_pt = f * K::vec4<float>(0, 0, -zn, 1);
  RGT_CHECK(Tests::Near(near_pt.z / near_pt.w, -1.0f));
  const K::vec4<float> far_pt = f * K::vec4<float>(0, 0, -zf, 1);
  RGT_CHECK(Tests::Near(far_pt.z / far_pt.w, 1.0f));
  // симметричный frustum эквивалентен perspective с fovy 90°
  const G::mat4 p = G::perspective(G::radians(90.0f), 1.0f, zn, zf);
  RGT_CHECK(Tests::NearM(f, p));
}

RGT_CASE(math_transform, look_at) {
  const K::vec3<float> eye(0, 0, 5), center(0, 0, 0), up(0, 1, 0);
  const G::mat4 v = G::lookAt(eye, center, up);
  // камера смотрит в -Z: origin перед камерой на расстоянии 5
  RGT_CHECK(Tests::Near4(v * K::vec4<float>(0, 0, 0, 1), K::vec4<float>(0, 0, -5, 1)));
  // позиция камеры → начало координат
  RGT_CHECK(Tests::Near4(v * K::vec4<float>(eye.x, eye.y, eye.z, 1),
    K::vec4<float>(0, 0, 0, 1)));
  // верхняя точка остаётся сверху
  const K::vec4<float> top = v * K::vec4<float>(0, 1, 0, 1);
  RGT_CHECK(top.y > 0.0f && Tests::Near(top.x, 0.0f));
  // lookAt * translation(eye) ≈ единичная (для этой конфигурации)
  RGT_CHECK(Tests::NearM(v * G::translation(eye), G::mat4()));
}