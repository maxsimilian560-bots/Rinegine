/**
 * @file
 * @brief Сюит math_vec: векторные операции Graphics над Kernel::vec2/3/4.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;

RGT_CASE(math_vec, dot) {
  RGT_CHECK(G::dot(K::vec2<float>(1, 2), K::vec2<float>(3, 4)) == 11.0f);
  RGT_CHECK(G::dot(K::vec3<float>(1, 2, 3), K::vec3<float>(4, 5, 6)) == 32.0f);
  RGT_CHECK(G::dot(K::vec4<float>(1, 2, 3, 4), K::vec4<float>(5, 6, 7, 8)) == 70.0f);
  RGT_CHECK(G::dot(K::vec3<double>(1.5, 2.5, 3.5), K::vec3<double>(2, 2, 2)) == 15.0);
  // ортогональные векторы
  RGT_CHECK(G::dot(K::vec3<float>(1, 0, 0), K::vec3<float>(0, 1, 0)) == 0.0f);
}

RGT_CASE(math_vec, cross) {
  const K::vec3<float> x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
  RGT_CHECK(G::cross(x, y) == z);
  RGT_CHECK(G::cross(y, z) == x);
  RGT_CHECK(G::cross(z, x) == y);
  // антикоммутативность
  RGT_CHECK(G::cross(y, x) == z * -1.0f);
  // параллельные → ноль
  RGT_CHECK(G::cross(x, x) == K::vec3<float>(0, 0, 0));
  // произвольный случай
  RGT_CHECK(G::cross(K::vec3<float>(1, 2, 3), K::vec3<float>(4, 5, 6)) ==
    K::vec3<float>(-3, 6, -3));
}

RGT_CASE(math_vec, length) {
  RGT_CHECK(G::length_squared(K::vec2<float>(3, 4)) == 25.0f);
  RGT_CHECK(G::length(K::vec2<float>(3, 4)) == 5.0f);
  RGT_CHECK(G::length(K::vec3<float>(2, 3, 6)) == 7.0f);
  RGT_CHECK(G::length(K::vec4<float>(1, 2, 2, 4)) == 5.0f);
  RGT_CHECK(G::length(K::vec3<double>(2, 3, 6)) == 7.0);
  RGT_CHECK(G::length(K::vec3<float>(0, 0, 0)) == 0.0f);
}

RGT_CASE(math_vec, normalize) {
  const K::vec3<float> n = G::normalize(K::vec3<float>(3, 4, 0));
  RGT_CHECK(Tests::Near(n.x, 0.6f) && Tests::Near(n.y, 0.8f) && n.z == 0.0f);
  RGT_CHECK(Tests::Near(G::length(n), 1.0f));
  // нулевой вектор не делится на ноль
  RGT_CHECK(G::normalize(K::vec3<float>(0, 0, 0)) == K::vec3<float>(0, 0, 0));
  RGT_CHECK(G::normalize(K::vec2<float>(0, 0)) == K::vec2<float>(0, 0));
}

RGT_CASE(math_vec, distance) {
  RGT_CHECK(G::distance(K::vec2<float>(0, 0), K::vec2<float>(3, 4)) == 5.0f);
  RGT_CHECK(G::distance(K::vec3<float>(1, 1, 1), K::vec3<float>(1, 1, 1)) == 0.0f);
  RGT_CHECK(G::distance(K::vec3<float>(0, 0, 0), K::vec3<float>(2, 3, 6)) == 7.0f);
}

RGT_CASE(math_vec, mix_reflect) {
  const K::vec3<float> a(0, 0, 0), b(10, 20, 30);
  RGT_CHECK(G::mix(a, b, 0.0f) == a);
  RGT_CHECK(G::mix(a, b, 1.0f) == b);
  RGT_CHECK(G::mix(a, b, 0.5f) == K::vec3<float>(5, 10, 15));
  // отражение падающего луча от горизонтали
  const K::vec3<float> r = G::reflect(K::vec3<float>(1, -1, 0), K::vec3<float>(0, 1, 0));
  RGT_CHECK(r == K::vec3<float>(1, 1, 0));
}

RGT_CASE(math_vec, min_max_clamp) {
  const K::vec3<float> a(1, 5, 3), b(4, 2, 6);
  RGT_CHECK(G::min(a, b) == K::vec3<float>(1, 2, 3));
  RGT_CHECK(G::max(a, b) == K::vec3<float>(4, 5, 6));
  RGT_CHECK(G::clamp(K::vec3<float>(-1, 3, 9), K::vec3<float>(0, 0, 0),
    K::vec3<float>(5, 5, 5)) == K::vec3<float>(0, 3, 5));
  RGT_CHECK(G::min(K::vec2<float>(1, 9), K::vec2<float>(2, 3)) == K::vec2<float>(1, 3));
}

RGT_CASE(math_vec, angles) {
  RGT_CHECK(Tests::Near(G::radians(180.0f), 3.14159265f, 1e-5f));
  RGT_CHECK(Tests::Near(G::degrees(3.14159265f), 180.0f, 1e-3f));
  RGT_CHECK(Tests::Near(G::degrees(G::radians(47.5f)), 47.5f, 1e-3f));
}

RGT_CASE(math_vec, constexpr_paths) {
  static_assert(G::dot(K::vec2<int>(1, 2), K::vec2<int>(3, 4)) == 11);
  static_assert(G::cross(K::vec3<int>(1, 0, 0), K::vec3<int>(0, 1, 0)).z == 1);
  static_assert(G::length_squared(K::vec3<int>(2, 3, 6)) == 49);
  static_assert(G::mix(K::vec2<int>(0, 0), K::vec2<int>(10, 20), 1).y == 20);
  RGT_CHECK(G::dot(K::vec2<int>(1, 2), K::vec2<int>(3, 4)) == 11);
  RGT_CHECK(G::length_squared(K::vec3<int>(2, 3, 6)) == 49);
}