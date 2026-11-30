/**
 * @file
 * @brief Тесты DSP-математики: затухание, панорама, Доплер, направления.
 */

RST_CASE(dsp_math, clamp_lerp) {
  RST_CHECK(Near(Clamp(5.0f, 0.0f, 1.0f), 1.0f));
  RST_CHECK(Near(Clamp(-5.0f, 0.0f, 1.0f), 0.0f));
  RST_CHECK(Near(Clamp(0.3f, 0.0f, 1.0f), 0.3f));
  RST_CHECK(Near(Lerp(2.0f, 6.0f, 0.5f), 4.0f));
  RST_CHECK(Near(Lerp(2.0f, 6.0f, 0.0f), 2.0f));
  RST_CHECK(Near(Lerp(2.0f, 6.0f, 1.0f), 6.0f));
}

RST_CASE(dsp_math, db_gain) {
  RST_CHECK(Near(DbToGain(0.0f), 1.0f));
  RST_CHECK(Near(DbToGain(-6.0f), 0.501187f, 1e-3f));
  RST_CHECK(Near(DbToGain(6.0f), 1.995262f, 1e-3f));
  RST_CHECK(Near(GainToDb(1.0f), 0.0f));
  RST_CHECK(Near(GainToDb(DbToGain(-12.0f)), -12.0f, 1e-3f));
  RST_CHECK(Near(GainToDb(0.0f), -100.0f));
}

RST_CASE(dsp_math, vec_helpers) {
  const Kernel::vec3<float> a(1, 2, 3), b(4, 5, 6);
  RST_CHECK(Near(Dot(a, b), 32.0f));
  RST_CHECK(Near3(Cross(a, b), Kernel::vec3<float>(-3, 6, -3)));
  RST_CHECK(Near(Length(Kernel::vec3<float>(3, 4, 0)), 5.0f));
  RST_CHECK(Near3(Normalize(Kernel::vec3<float>(0, 0, -5)),
                  Kernel::vec3<float>(0, 0, -1)));
  RST_CHECK(Near3(Normalize(Kernel::vec3<float>(0, 0, 0)),
                  Kernel::vec3<float>(0, 0, 0)));
}

RST_CASE(dsp_math, attenuation_inverse) {
  using M = AttenuationModel;
  RST_CHECK(Near(DistanceGain(M::Inverse, 0.5f, 1, 100, 1), 1.0f));
  RST_CHECK(Near(DistanceGain(M::Inverse, 1.0f, 1, 100, 1), 1.0f));
  RST_CHECK(Near(DistanceGain(M::Inverse, 2.0f, 1, 100, 1), 0.5f));
  RST_CHECK(Near(DistanceGain(M::Inverse, 3.0f, 1, 100, 2), 0.2f, 1e-3f));
}

RST_CASE(dsp_math, attenuation_linear) {
  using M = AttenuationModel;
  RST_CHECK(Near(DistanceGain(M::Linear, 0.5f, 1, 11, 1), 1.0f));
  RST_CHECK(Near(DistanceGain(M::Linear, 6.0f, 1, 11, 1), 0.5f));
  RST_CHECK(Near(DistanceGain(M::Linear, 11.0f, 1, 11, 1), 0.0f));
  RST_CHECK(Near(DistanceGain(M::Linear, 50.0f, 1, 11, 1), 0.0f));
}

RST_CASE(dsp_math, attenuation_exponential_none) {
  using M = AttenuationModel;
  RST_CHECK(Near(DistanceGain(M::Exponential, 1.0f, 1, 100, 1), 1.0f));
  RST_CHECK(Near(DistanceGain(M::Exponential, 2.0f, 1, 100, 1), 0.5f));
  RST_CHECK(Near(DistanceGain(M::Exponential, 4.0f, 1, 100, 2), 0.0625f));
  RST_CHECK(Near(DistanceGain(M::Off, 1000.0f, 1, 100, 1), 1.0f));
}

RST_CASE(dsp_math, pan_equal_power) {
  float l = 0, r = 0;
  EqualPowerPan(0.0f, l, r);
  RST_CHECK(Near(l, 0.70710678f, 1e-3f));
  RST_CHECK(Near(r, 0.70710678f, 1e-3f));
  EqualPowerPan(Pi / 2.0f, l, r);
  RST_CHECK(Near(l, 0.0f, 1e-3f));
  RST_CHECK(Near(r, 1.0f, 1e-3f));
  EqualPowerPan(-Pi / 2.0f, l, r);
  RST_CHECK(Near(l, 1.0f, 1e-3f));
  RST_CHECK(Near(r, 0.0f, 1e-3f));
  for (float az = -Pi; az <= Pi; az += Pi / 8.0f) {
    EqualPowerPan(az, l, r);
    RST_CHECK(Near(l * l + r * r, 1.0f, 1e-3f));
  }
}

RST_CASE(dsp_math, doppler) {
  const Kernel::vec3<float> zero(0, 0, 0);
  const Kernel::vec3<float> dir(0, 0, -1); // слушатель → источник (впереди)
  RST_CHECK(Near(DopplerRatio(zero, zero, dir), 1.0f));
  // Источник летит К слушателю (вдоль +Z): частота выше.
  RST_CHECK(DopplerRatio(Kernel::vec3<float>(0, 0, 30), zero, dir) > 1.0f);
  // Источник удаляется: частота ниже.
  RST_CHECK(DopplerRatio(Kernel::vec3<float>(0, 0, -30), zero, dir) < 1.0f);
  // Слушатель летит к источнику: частота выше.
  RST_CHECK(DopplerRatio(zero, Kernel::vec3<float>(0, 0, -30), dir) > 1.0f);
  // Сверхзвуковые скорости ограничены.
  const float fast = DopplerRatio(Kernel::vec3<float>(0, 0, 10000), zero, dir);
  RST_CHECK(fast <= 2.0f && fast >= 0.5f);
}

RST_CASE(dsp_math, direction) {
  ListenerBasis basis; // position 0, forward -Z, up +Y
  const Direction front = ComputeDirection(basis, Kernel::vec3<float>(0, 0, -5));
  RST_CHECK(Near(front.azimuth, 0.0f, 1e-3f));
  RST_CHECK(Near(front.distance, 5.0f));
  const Direction right = ComputeDirection(basis, Kernel::vec3<float>(5, 0, 0));
  RST_CHECK(Near(right.azimuth, Pi / 2.0f, 1e-3f));
  const Direction left = ComputeDirection(basis, Kernel::vec3<float>(-5, 0, 0));
  RST_CHECK(Near(left.azimuth, -Pi / 2.0f, 1e-3f));
  const Direction up = ComputeDirection(basis, Kernel::vec3<float>(0, 5, 0));
  RST_CHECK(Near(up.elevation, Pi / 2.0f, 1e-3f));
  const Direction behind = ComputeDirection(basis, Kernel::vec3<float>(0, 0, 5));
  RST_CHECK(Near(__builtin_fabsf(behind.azimuth), Pi, 1e-3f));
  const Direction same = ComputeDirection(basis, Kernel::vec3<float>(0, 0, 0));
  RST_CHECK(Near(same.distance, 0.0f));
}