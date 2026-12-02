/**
 * @file
 * @brief Сюит math_mat4: статическая mat4 — хранение, умножение (SSE2/AVX/
 * скаляр), транспонирование, определитель, обратная матрица.
 */

namespace G = Rinegine::Graphics;
namespace K = Rinegine::Kernel;

RGT_CASE(math_mat4, layout) {
  static_assert(sizeof(G::mat4) == 64);
  static_assert(alignof(G::mat4) == 16);
  const G::mat4 id;
  // column-major: data[col*4+row]
  RGT_CHECK(id.data[0] == 1.0f && id.data[5] == 1.0f &&
            id.data[10] == 1.0f && id.data[15] == 1.0f);
  RGT_CHECK(id.data[1] == 0.0f && id.data[4] == 0.0f);
  RGT_CHECK(id.at(0, 0) == 1.0f && id.at(1, 0) == 0.0f);
  RGT_CHECK(id.column(3) == K::vec4<float>(0, 0, 0, 1));
  RGT_CHECK(id.row(0) == K::vec4<float>(1, 0, 0, 0));
}

RGT_CASE(math_mat4, constructors) {
  const G::mat4 d(3.0f);
  RGT_CHECK(d.at(0, 0) == 3.0f && d.at(1, 1) == 3.0f && d.at(3, 3) == 3.0f);
  RGT_CHECK(d.at(0, 1) == 0.0f);
  const float src[16] = {
    1, 2, 3, 4,      // колонка 0
    5, 6, 7, 8,      // колонка 1
    9, 10, 11, 12,   // колонка 2
    13, 14, 15, 16   // колонка 3
  };
  const G::mat4 m(src);
  RGT_CHECK(m.at(0, 0) == 1.0f && m.at(3, 0) == 4.0f);
  RGT_CHECK(m.at(0, 3) == 13.0f && m.at(3, 3) == 16.0f);
  const G::mat4 c(K::vec4<float>(1, 0, 0, 0), K::vec4<float>(0, 2, 0, 0),
                  K::vec4<float>(0, 0, 3, 0), K::vec4<float>(0, 0, 0, 4));
  RGT_CHECK(c != G::mat4(src)); // разные матрицы
  RGT_CHECK(c.at(1, 1) == 2.0f && c.at(2, 2) == 3.0f && c.at(3, 3) == 4.0f);
  RGT_CHECK(G::mat4::zero() == G::mat4(0.0f));
}

RGT_CASE(math_mat4, identity_mul) {
  const float src[16] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53 };
  const G::mat4 m(src);
  RGT_CHECK(Tests::NearM(G::mat4() * m, m));
  RGT_CHECK(Tests::NearM(m * G::mat4(), m));
}

RGT_CASE(math_mat4, mul_known) {
  // T(1,2,3) * S(2,2,2): масштаб, затем перенос
  const G::mat4 t = G::translation(K::vec3<float>(1, 2, 3));
  const G::mat4 s = G::scaling(K::vec3<float>(2, 2, 2));
  const G::mat4 ts = t * s;
  const K::vec4<float> p = ts * K::vec4<float>(1, 1, 1, 1);
  RGT_CHECK(Tests::Near4(p, K::vec4<float>(3, 4, 5, 1)));
  // некоммутативность: S*T даёт другую точку
  const G::mat4 st = s * t;
  const K::vec4<float> q = st * K::vec4<float>(1, 1, 1, 1);
  RGT_CHECK(Tests::Near4(q, K::vec4<float>(4, 6, 8, 1)));
  // диагональные: поэлементное произведение диагоналей
  const G::mat4 dd = G::mat4(2.0f) * G::mat4(3.0f);
  RGT_CHECK(dd.at(0, 0) == 6.0f && dd.at(3, 3) == 6.0f && dd.at(0, 3) == 0.0f);
}

RGT_CASE(math_mat4, mul_simd_vs_scalar) {
  // детерминированный LCG: сверяем SIMD-путь с ручным скалярным умножением
  unsigned int seed = 12345;
  auto next = [&seed]() {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>(seed % 1000) / 100.0f - 5.0f;
  };
  for (int iter = 0; iter < 32; ++iter) {
    float a[16], b[16];
    for (int i = 0; i < 16; ++i) { a[i] = next(); b[i] = next(); }
    const G::mat4 ma(a), mb(b);
    const G::mat4 got = ma * mb;
    for (int j = 0; j < 4; ++j) {
      for (int i = 0; i < 4; ++i) {
        float want = 0;
        for (int k = 0; k < 4; ++k) want += a[k * 4 + i] * b[j * 4 + k];
        RGT_REQUIRE(Tests::Near(got.m[j][i], want, 1e-3f));
      }
    }
  }
}

RGT_CASE(math_mat4, vec_transform) {
  const G::mat4 m = G::translation(K::vec3<float>(10, 20, 30));
  const K::vec4<float> p = m * K::vec4<float>(1, 2, 3, 1);
  RGT_CHECK(Tests::Near4(p, K::vec4<float>(11, 22, 33, 1)));
  // w=0 (направление) переносом не меняется
  const K::vec4<float> d = m * K::vec4<float>(1, 2, 3, 0);
  RGT_CHECK(Tests::Near4(d, K::vec4<float>(1, 2, 3, 0)));
  const G::mat4 s = G::scaling(K::vec3<float>(2, 3, 4));
  RGT_CHECK(Tests::Near4(s * K::vec4<float>(1, 1, 1, 1), K::vec4<float>(2, 3, 4, 1)));
}

RGT_CASE(math_mat4, transpose) {
  const float src[16] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
  const G::mat4 m(src);
  const G::mat4 t = m.transposed();
  RGT_CHECK(t.at(0, 1) == m.at(1, 0));
  RGT_CHECK(t.at(3, 0) == m.at(0, 3));
  RGT_CHECK(t.transposed() == m);
  // (A*B)^T == B^T * A^T
  const G::mat4 a = G::translation(K::vec3<float>(1, 2, 3));
  const G::mat4 b = G::scaling(K::vec3<float>(4, 5, 6));
  RGT_CHECK(Tests::NearM((a * b).transposed(), b.transposed() * a.transposed()));
}

RGT_CASE(math_mat4, determinant) {
  RGT_CHECK(G::mat4().determinant() == 1.0f);
  RGT_CHECK(G::mat4(2.0f).determinant() == 16.0f);
  RGT_CHECK(G::mat4::zero().determinant() == 0.0f);
  const G::mat4 s = G::scaling(K::vec3<float>(2, 3, 4));
  RGT_CHECK(Tests::Near(s.determinant(), 24.0f));
  // перенос не меняет определитель
  RGT_CHECK(Tests::Near(G::translation(K::vec3<float>(9, 9, 9)).determinant(), 1.0f));
  // вырожденная: две одинаковые колонки
  float src[16] = { 1, 2, 3, 4, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
  RGT_CHECK(Tests::Near(G::mat4(src).determinant(), 0.0f));
}

RGT_CASE(math_mat4, inverse) {
  const G::mat4 s = G::scaling(K::vec3<float>(2, 4, 8));
  const G::mat4 si = s.inverted();
  RGT_CHECK(Tests::Near(si.at(0, 0), 0.5f) && Tests::Near(si.at(1, 1), 0.25f) &&
            Tests::Near(si.at(2, 2), 0.125f));
  RGT_CHECK(Tests::NearM(s * si, G::mat4()));
  const G::mat4 t = G::translation(K::vec3<float>(3, -4, 5));
  RGT_CHECK(Tests::NearM(t * t.inverted(), G::mat4()));
  // произвольная обратимая матрица
  const float src[16] = { 4, 0, 0, 0, 0, 3, 0, 0, 0, 0, 2, 0, 7, 8, 9, 1 };
  const G::mat4 m(src);
  RGT_CHECK(Tests::NearM(m * m.inverted(), G::mat4(), 1e-3f));
  RGT_CHECK(Tests::NearM(m.inverted() * m, G::mat4(), 1e-3f));
  // вырожденная → ноль
  RGT_CHECK(G::mat4::zero().inverted() == G::mat4::zero());
}

RGT_CASE(math_mat4, constexpr_paths) {
  static_assert(G::mat4().determinant() == 1.0f);
  static_assert((G::mat4(2.0f) * G::mat4(3.0f)).at(0, 0) == 6.0f);
  static_assert(G::mat4(2.0f).transposed().at(1, 1) == 2.0f);
  static_assert(G::mat4(2.0f).inverted().at(0, 0) == 0.5f);
  constexpr G::mat4 cm = G::translation(K::vec3<float>(1, 2, 3));
  static_assert(cm.at(0, 3) == 1.0f);
  RGT_CHECK(G::mat4().determinant() == 1.0f);
  RGT_CHECK(cm.at(0, 3) == 1.0f);
}