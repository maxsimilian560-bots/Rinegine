/**
 * @file
 * @brief Тесты параметрического HRTF: ITD, симметрия фронта, head-shadow,
 * ограниченность выхода.
 */

RST_CASE(dsp_hrtf, itd_sign) {
  RST_CHECK(Near(ParametricHrtf::ItdSeconds(0.0f), 0.0f));
  RST_CHECK(ParametricHrtf::ItdSeconds(Pi / 2.0f) > 0.0f);
  RST_CHECK(ParametricHrtf::ItdSeconds(-Pi / 2.0f) < 0.0f);
  // Максимум ~0.66 мс (Woodworth, r=0.0875).
  RST_CHECK(ParametricHrtf::ItdSeconds(Pi / 2.0f) < 0.001f);
  RST_CHECK(Near(ParametricHrtf::ItdSeconds(0.5f),
                 -ParametricHrtf::ItdSeconds(-0.5f), 1e-6f));
}

RST_CASE(dsp_hrtf, front_symmetry) {
  ParametricHrtf h;
  h.Init(48000.0f);
  h.SetDirection(0.0f, 0.0f);
  float buf[1024 * 2];
  for (int i = 0; i < 1024; ++i) {
    const float s = __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    buf[i * 2] = s;
    buf[i * 2 + 1] = s;
  }
  h.Process(buf, 1024, 2);
  bool symmetric = true;
  for (int i = 100; i < 1024; ++i)
    if (!Near(buf[i * 2], buf[i * 2 + 1], 1e-5f)) symmetric = false;
  RST_CHECK(symmetric);
}

RST_CASE(dsp_hrtf, right_source_shadow) {
  ParametricHrtf h;
  h.Init(48000.0f);
  h.SetDirection(Pi / 2.0f, 0.0f); // источник строго справа
  float buf[4096 * 2];
  for (int i = 0; i < 4096; ++i) {
    const float s = __builtin_sinf(2.0f * Pi * 3000.0f * i / 48000.0f);
    buf[i * 2] = s;
    buf[i * 2 + 1] = s;
  }
  h.Process(buf, 4096, 2);
  const float l = Tests::Rms(buf + 2048 * 2, 2048, 2, 0);
  const float r = Tests::Rms(buf + 2048 * 2, 2048, 2, 1);
  // Правое ухо громче левого (head-shadow глушит контралатеральное).
  RST_CHECK(r > l * 1.5f);
}

RST_CASE(dsp_hrtf, left_source_shadow) {
  ParametricHrtf h;
  h.Init(48000.0f);
  h.SetDirection(-Pi / 2.0f, 0.0f);
  float buf[4096 * 2];
  for (int i = 0; i < 4096; ++i) {
    const float s = __builtin_sinf(2.0f * Pi * 3000.0f * i / 48000.0f);
    buf[i * 2] = s;
    buf[i * 2 + 1] = s;
  }
  h.Process(buf, 4096, 2);
  const float l = Tests::Rms(buf + 2048 * 2, 2048, 2, 0);
  const float r = Tests::Rms(buf + 2048 * 2, 2048, 2, 1);
  RST_CHECK(l > r * 1.5f);
}

RST_CASE(dsp_hrtf, bounded_output) {
  ParametricHrtf h;
  h.Init(48000.0f);
  h.SetDirection(1.0f, 0.3f);
  float buf[2048 * 2];
  uint32_t lcg = 42;
  for (int i = 0; i < 2048 * 2; ++i) {
    lcg = lcg * 1664525u + 1013904223u;
    buf[i] = static_cast<float>(lcg >> 8) / 8388608.0f - 1.0f;
  }
  h.Process(buf, 2048, 2);
  bool bounded = true;
  for (int i = 0; i < 2048 * 2; ++i)
    if (!(buf[i] > -4.0f && buf[i] < 4.0f)) bounded = false;
  RST_CHECK(bounded);
}