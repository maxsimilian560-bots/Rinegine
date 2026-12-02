#pragma once
/**
 * @file
 * @brief Tests for Matrix<T>, RG_3DMatrix<T> and matrix helpers
 * (include/matrix.hpp).
 *
 * Matrix::operator* / operator*= are not covered: they call s_calloc,
 * which is declared nowhere and defined nowhere in the WIP kernel
 * (link error). See README.md "Known issues".
 */

RGT_CASE(matrix, init_get_set) {
  Matrix<int> m(3, 2);
  RGT_CHECK(m.size(0) == 3); // width
  RGT_CHECK(m.size(1) == 2); // height
  RGT_CHECK(m.size(2) == 6); // total
  RGT_CHECK(!m.empty());
  for (size_t y = 0; y < 2; ++y)
    for (size_t x = 0; x < 3; ++x)
      m.get(x, y) = static_cast<int>(y * 3 + x);
  RGT_CHECK(m.get(0, 0) == 0);
  RGT_CHECK(m.get(2, 1) == 5);
  RGT_CHECK(m.get_mat()[4] == 4);
}

RGT_CASE(matrix, row_access) {
  Matrix<int> m(2, 2);
  m.get(0, 0) = 1; m.get(1, 0) = 2;
  m.get(0, 1) = 3; m.get(1, 1) = 4;
  int* row = m[1];
  RGT_CHECK(row[0] == 3);
  RGT_CHECK(row[1] == 4);
  row[0] = 30;
  RGT_CHECK(m.get(0, 1) == 30);

  RGT_CHECK(m(1, 0) == 2);
  m(1, 0) = 20;
  RGT_CHECK(m.get(1, 0) == 20);

  Kernel::vec2<size_t> pos{ 1, 1 };
  RGT_CHECK(m[pos] == 4);
  RGT_CHECK(m.get(pos) == 4);
  RGT_CHECK(m(pos) == 4);
}

RGT_CASE(matrix, fill_from_array) {
  int data[] = { 1, 2, 3, 4, 5, 6 };
  Matrix<int> m(3, 2, data);
  RGT_CHECK(m.get(0, 0) == 1);
  RGT_CHECK(m.get(2, 1) == 6);

  Matrix<int> n;
  n.init(3, 2, data);
  RGT_CHECK(n.get(1, 1) == 5);
  n.reInit(2, 1, data);
  RGT_CHECK(n.size(0) == 2);
  RGT_CHECK(n.size(1) == 1);
  RGT_CHECK(n.get(1, 0) == 2);
}

RGT_CASE(matrix, resize_clear) {
  Matrix<int> m(2, 2);
  m.get(0, 0) = 7;
  m.resize(3, 3);
  RGT_CHECK(m.size(0) == 3);
  RGT_CHECK(m.size(1) == 3);
  m.clear();
  RGT_CHECK(m.empty());
  RGT_CHECK(m.size(0) == 0);
  RGT_CHECK(m.size(1) == 0);
  m.resize(0, 5); // zero area clears
  RGT_CHECK(m.empty());

  Kernel::vec2<size_t> dims{ 2, 4 };
  m.resize(dims);
  RGT_CHECK(m.size(0) == 2);
  RGT_CHECK(m.size(1) == 4);
}

RGT_CASE(matrix, scale) {
  Matrix<int> m(2, 2);
  m.get(0, 0) = 1; m.get(1, 0) = 2;
  m.get(0, 1) = 3; m.get(1, 1) = 4;
  m.scale(2);
  RGT_REQUIRE(m.size(0) == 4);
  RGT_REQUIRE(m.size(1) == 4);
  RGT_CHECK(m.get(0, 0) == 1);
  RGT_CHECK(m.get(1, 0) == 1);
  RGT_CHECK(m.get(2, 0) == 2);
  RGT_CHECK(m.get(3, 1) == 2);
  RGT_CHECK(m.get(0, 2) == 3);
  RGT_CHECK(m.get(3, 3) == 4);
}

RGT_CASE(matrix, place) {
  Matrix<int> big(4, 4);
  for (size_t y = 0; y < 4; ++y)
    for (size_t x = 0; x < 4; ++x)
      big.get(x, y) = 0;
  Matrix<int> small(2, 2);
  small.get(0, 0) = 1; small.get(1, 0) = 2;
  small.get(0, 1) = 3; small.get(1, 1) = 4;

  big.place(Kernel::vec2<int>{ 1, 1 }, small);
  RGT_CHECK(big.get(1, 1) == 1);
  RGT_CHECK(big.get(2, 1) == 2);
  RGT_CHECK(big.get(1, 2) == 3);
  RGT_CHECK(big.get(2, 2) == 4);
  RGT_CHECK(big.get(0, 0) == 0);
  RGT_CHECK(big.get(3, 3) == 0);
}

RGT_CASE(matrix, special_mat_multi) {
  Matrix<int> m1(2, 2), m2(2, 2);
  m1.get(0, 0) = 1; m1.get(1, 0) = 2;
  m1.get(0, 1) = 3; m1.get(1, 1) = 4;
  m2.get(0, 0) = 5; m2.get(1, 0) = 6;
  m2.get(0, 1) = 7; m2.get(1, 1) = 8;
  // get(i, pos1) walks row pos1 of m1; get(pos2, i) walks column pos2 of m2:
  // row 0 of m1 [1,2] dot column 0 of m2 [5,7] = 1*5 + 2*7 = 19
  RGT_CHECK(SpecialMatMulti(m1, m2, 0, 0) == 19);
  // row 1 of m1 [3,4] dot column 1 of m2 [6,8] = 3*6 + 4*8 = 50
  RGT_CHECK(SpecialMatMulti(m1, m2, 1, 1) == 50);
}

RGT_CASE(matrix, count_mat_minus) {
  Matrix<int> m1(2, 2), m2(2, 2);
  m1.get(0, 0) = 1; m1.get(1, 0) = 3;
  m2.get(0, 0) = 5; m2.get(0, 1) = 6;
  RGT_CHECK(CountMatMinus(m1, m2, 0, 0) == false);
  m1.get(1, 0) = -3; // one negative -> odd parity
  RGT_CHECK(CountMatMinus(m1, m2, 0, 0) == true);
  m2.get(0, 1) = -6; // two negatives -> even parity
  RGT_CHECK(CountMatMinus(m1, m2, 0, 0) == false);
}

RGT_CASE(matrix, matrix3d_init_get_set) {
  RG_3DMatrix<int> m(2, 3, 4);
  RGT_CHECK(m.size(0) == 2);
  RGT_CHECK(m.size(1) == 3);
  RGT_CHECK(m.size(2) == 4);
  RGT_CHECK(m.size(3) == 24);
  RGT_CHECK(!m.empty());
  for (size_t z = 0; z < 4; ++z)
    for (size_t y = 0; y < 3; ++y)
      for (size_t x = 0; x < 2; ++x)
        m.get(x, y, z) = static_cast<int>(z * 6 + y * 2 + x);
  RGT_CHECK(m.get(0, 0, 0) == 0);
  RGT_CHECK(m.get(1, 2, 3) == 23);
  RGT_CHECK(m.get_mat()[23] == 23);

  Kernel::vec3<size_t> pos{ 1, 2, 3 };
  RGT_CHECK(m.get(pos) == 23);
}

RGT_CASE(matrix, matrix3d_fill_single_slice) {
  // scalar fill is only layout-consistent for z == 1 (see README known issues)
  RG_3DMatrix<int> m;
  m.fill(2, 2, 1, 7);
  RGT_CHECK(m.size(2) == 1);
  RGT_CHECK(m.get(0, 0, 0) == 7);
  RGT_CHECK(m.get(1, 1, 0) == 7);

  int data[] = { 1, 2, 3, 4 };
  RG_3DMatrix<int> n(2, 2, 1, data);
  RGT_CHECK(n.get(1, 1, 0) == 4);
}

RGT_CASE(matrix, matrix3d_clear) {
  RG_3DMatrix<int> m(2, 2, 2);
  m.clear();
  RGT_CHECK(m.empty());
  RGT_CHECK(m.size(0) == 0);
  m.init(1, 1, 1);
  RGT_CHECK(!m.empty());
  m.resize(0, 0, 0);
  RGT_CHECK(m.empty());
}

RGT_CASE(matrix, matrix3d_alias) {
  Matrix3D<int> m(2, 2, 2); // canonical alias of RG_3DMatrix
  m.get(1, 1, 1) = 42;
  RGT_CHECK(m.get(1, 1, 1) == 42);
  RGT_CHECK(m.size(3) == 8);
}

RGT_CASE(matrix, fill_scalar) {
  Matrix<int> m(3, 2);
  m.fill(7);
  for (size_t y = 0; y < 2; ++y)
    for (size_t x = 0; x < 3; ++x)
      RGT_CHECK(m.get(x, y) == 7);
}

RGT_CASE(matrix, fill_xy_scalar) {
  Matrix<int> m;
  m.fill(3, 2, 5);
  RGT_CHECK(m.size(0) == 3);
  RGT_CHECK(m.size(1) == 2);
  for (size_t y = 0; y < 2; ++y)
    for (size_t x = 0; x < 3; ++x)
      RGT_CHECK(m.get(x, y) == 5);
  Matrix<int> c(2, 2, 9); // ctor x,y,scalar
  RGT_CHECK(c.get(0, 0) == 9);
  RGT_CHECK(c.get(1, 1) == 9);
}

RGT_CASE(matrix, random_fill_range) {
  srand(123);
  Matrix<double> m(8, 8);
  m.randomFill(1.0);
  bool in_range = true;
  for (size_t i = 0; i < 64; ++i)
    if (m.get_mat()[i] < 0.0 || m.get_mat()[i] > 1.0) in_range = false;
  RGT_CHECK(in_range);
}

RGT_CASE(matrix, random_bool_fill) {
  srand(7);
  Matrix<int> m(6, 6);
  m.randomBoolFill(0.5);
  bool binary = true;
  for (size_t i = 0; i < 36; ++i)
    if (m.get_mat()[i] != 0 && m.get_mat()[i] != 1) binary = false;
  RGT_CHECK(binary);
}

RGT_CASE(matrix, random_add_fill_keeps_ones) {
  srand(99);
  Matrix<double> m(4, 4);
  m.get(0, 0) = 1.0;
  m.randomAddFill(0.3, 1.0);
  RGT_CHECK(m.get(0, 0) == 1.0); // cells equal to 1 are never overwritten
  bool ok = true;
  for (size_t i = 0; i < 16; ++i) {
    double v = m.get_mat()[i];
    if (!(v == 0.0 || v == 1.0 || v > 0.3)) ok = false;
  }
  RGT_CHECK(ok);
}

RGT_CASE(matrix, random_bool_add_fill_keeps_ones) {
  srand(55);
  Matrix<int> m(4, 4);
  m.get(2, 2) = 1;
  m.randomBoolAddFill(0.5);
  RGT_CHECK(m.get(2, 2) == 1);
  bool binary = true;
  for (size_t i = 0; i < 16; ++i)
    if (m.get_mat()[i] != 0 && m.get_mat()[i] != 1) binary = false;
  RGT_CHECK(binary);
}

RGT_CASE(matrix, smooth_scale_anchors) {
  Matrix<double> m(2, 2);
  m.get(0, 0) = 1; m.get(1, 0) = 2;
  m.get(0, 1) = 3; m.get(1, 1) = 4;
  m.smoothScale(2);
  RGT_CHECK(m.size(0) == 4);
  RGT_CHECK(m.size(1) == 4);
  // anchors (multiples of the factor) keep the original values
  RGT_CHECK(m.get(0, 0) == 1);
  RGT_CHECK(m.get(2, 0) == 2);
  RGT_CHECK(m.get(0, 2) == 3);
  RGT_CHECK(m.get(2, 2) == 4);
  // smoothing: (3,3) = m01/2 + m10/2 = 1.5 + 1 = 2.5; (1,1) has no
  // in-range neighbours and stays 0
  RGT_CHECK(m.get(3, 3) == 2.5);
  RGT_CHECK(m.get(1, 1) == 0);
}

RGT_CASE(matrix, matrix3d_reinit_ptr) {
  Matrix3D<int> m(2, 2, 2);
  int arr[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
  m.reInit(2, 2, 2, arr);
  RGT_CHECK(m.get(0, 0, 0) == 1);
  RGT_CHECK(m.get(1, 1, 1) == 8);
  RGT_CHECK(m.size(3) == 8);
}
