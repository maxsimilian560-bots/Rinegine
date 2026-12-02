#pragma once
/**
 * @file
 * @brief Tests for vec2/vec3/vec4 (include/vec.hpp).
 */

RGT_CASE(vec, vec2_arithmetic) {
  vec2<float> a{ 1.f, 2.f }, b{ 3.f, 4.f };
  RGT_CHECK((a + b) == vec2<float>(4.f, 6.f));
  RGT_CHECK((b - a) == vec2<float>(2.f, 2.f));
  RGT_CHECK((a * b) == vec2<float>(3.f, 8.f));
  RGT_CHECK((b / a) == vec2<float>(3.f, 2.f));
}

RGT_CASE(vec, vec2_scalar) {
  vec2<float> a{ 1.f, 2.f };
  RGT_CHECK((a + 1.f) == vec2<float>(2.f, 3.f));
  RGT_CHECK((a - 1.f) == vec2<float>(0.f, 1.f));
  RGT_CHECK((a * 2.f) == vec2<float>(2.f, 4.f));
  RGT_CHECK((a / 2.f) == vec2<float>(0.5f, 1.f));
  vec2<float> s(3.f);
  RGT_CHECK(s.x == 3.f && s.y == 3.f);
}

RGT_CASE(vec, vec3_arithmetic) {
  vec3<int> a{ 1, 2, 3 }, b{ 4, 5, 6 };
  RGT_CHECK((a + b) == vec3<int>(5, 7, 9));
  RGT_CHECK((b - a) == vec3<int>(3, 3, 3));
  RGT_CHECK((a * b) == vec3<int>(4, 10, 18));
  RGT_CHECK((b / a) == vec3<int>(4, 2, 2));
  RGT_CHECK((a * 2) == vec3<int>(2, 4, 6));
  RGT_CHECK((a + 1) == vec3<int>(2, 3, 4));
}

RGT_CASE(vec, vec4_arithmetic) {
  vec4<double> a{ 1., 2., 3., 4. }, b{ 5., 6., 7., 8. };
  RGT_CHECK((a + b) == vec4<double>(6., 8., 10., 12.));
  RGT_CHECK((b - a) == vec4<double>(4., 4., 4., 4.));
  RGT_CHECK((a * b) == vec4<double>(5., 12., 21., 32.));
  RGT_CHECK((b / a) == vec4<double>(5., 3., 7. / 3., 2.));
  RGT_CHECK((a * 2.) == vec4<double>(2., 4., 6., 8.));
}

RGT_CASE(vec, compound_assign) {
  vec2<int> a{ 1, 2 };
  a += vec2<int>(3, 4);
  RGT_CHECK(a == vec2<int>(4, 6));
  a -= vec2<int>(1, 1);
  RGT_CHECK(a == vec2<int>(3, 5));
  a *= vec2<int>(2, 2);
  RGT_CHECK(a == vec2<int>(6, 10));
  a /= vec2<int>(3, 5);
  RGT_CHECK(a == vec2<int>(2, 2));

  vec3<int> v{ 1, 1, 1 };
  v += vec3<int>(1, 2, 3);
  RGT_CHECK(v == vec3<int>(2, 3, 4));
  vec4<int> w{ 1, 1, 1, 1 };
  w *= vec4<int>(2, 3, 4, 5);
  RGT_CHECK(w == vec4<int>(2, 3, 4, 5));
}

RGT_CASE(vec, compare) {
  vec2<int> a{ 1, 2 }, b{ 1, 2 }, c{ 2, 1 };
  RGT_CHECK(a == b);
  RGT_CHECK(a != c);
  RGT_CHECK(!(a != b));
  RGT_CHECK(!(a == c));
}

RGT_CASE(vec, indexing_aliases) {
  vec3<float> v{ 1.f, 2.f, 3.f };
  RGT_CHECK(v[0] == 1.f);
  RGT_CHECK(v[1] == 2.f);
  RGT_CHECK(v[2] == 3.f);
  RGT_CHECK(v.r == 1.f && v.g == 2.f && v.b == 3.f);
  RGT_CHECK(v.s == 1.f && v.t == 2.f && v.p == 3.f);
  v[1] = 9.f;
  RGT_CHECK(v.y == 9.f);

  vec4<float> q{ 1.f, 2.f, 3.f, 4.f };
  RGT_CHECK(q.w == 4.f);
  RGT_CHECK(q.a == 4.f);
  RGT_CHECK(q.q == 4.f);
  RGT_CHECK(q.data[3] == 4.f);

  vec2<float> t{ 5.f, 6.f };
  RGT_CHECK(t.s == 5.f && t.t == 6.f);
}

RGT_CASE(vec, conversions) {
  vec2<float> v2{ 1.f, 2.f };
  vec3<float> v3(v2);
  RGT_CHECK(v3 == vec3<float>(1.f, 2.f, 0.f));
  vec4<float> v4(v2);
  RGT_CHECK(v4 == vec4<float>(1.f, 2.f, 0.f, 0.f));

  vec3<float> w3{ 3.f, 4.f, 5.f };
  vec2<float> from3(w3);
  RGT_CHECK(from3 == vec2<float>(3.f, 4.f));
  vec4<float> w4(v3);
  RGT_CHECK(w4 == vec4<float>(1.f, 2.f, 0.f, 0.f));

  vec4<float> x4{ 6.f, 7.f, 8.f, 9.f };
  vec3<float> x3(x4);
  RGT_CHECK(x3 == vec3<float>(6.f, 7.f, 8.f));
  vec2<float> x2(x4);
  RGT_CHECK(x2 == vec2<float>(6.f, 7.f));
}

RGT_CASE(vec, default_zero) {
  vec2<int> a;
  RGT_CHECK(a.x == 0 && a.y == 0);
  vec3<int> b;
  RGT_CHECK(b.x == 0 && b.y == 0 && b.z == 0);
  vec4<int> c;
  RGT_CHECK(c.x == 0 && c.y == 0 && c.z == 0 && c.w == 0);
  vec2<double> d;
  RGT_CHECK(d.x == 0. && d.y == 0.);
}

RGT_CASE(vec, bool_vectors) {
  bvec2 a{ true, false };
  RGT_CHECK(a.x == true);
  RGT_CHECK(a[1] == false);
  RGT_CHECK(a == bvec2(true, false));
  RGT_CHECK(a != bvec2(false, true));
  bvec3 b{ true, true, false };
  RGT_CHECK(b.z == false);
  bvec4 c{ true, false, true, false };
  RGT_CHECK(c.w == false);
}

RGT_CASE(vec, constexpr_vectors) {
  static_assert(vec2<int>(1, 2) + vec2<int>(3, 4) == vec2<int>(4, 6));
  static_assert(vec3<int>(1, 2, 3) * 2 == vec3<int>(2, 4, 6));
  static_assert(vec4<int>(1, 2, 3, 4).w == 4);
  constexpr vec3<float> a(1.f, 2.f, 3.f);
  constexpr vec3<float> b = a + vec3<float>(1.f, 1.f, 1.f);
  static_assert(b.y == 3.f);
  constexpr vec2<float> c(vec3<float>(7.f, 8.f, 9.f));
  static_assert(c.x == 7.f && c.y == 8.f);
  constexpr vec4<float> d(vec3<float>(1.f, 2.f, 3.f));
  static_assert(d.z == 3.f && d.w == 0.f);
  RGT_CHECK(b.y == 3.f);
  RGT_CHECK(d.w == 0.f);
}
