/**
 * @file
 * @brief Тесты эффектов: Gain/Panner/LowPass/Reverb/Hrtf, цепочки,
 * выключение эффекта.
 */

RST_CASE(effects, gain) {
  GainEffect g(0.5f);
  float buf[8] = { 1, 1, -0.5f, -0.5f, 0.2f, 0.2f, 0, 0 };
  g.Process(buf, 4, 2, 48000);
  RST_CHECK(Near(buf[0], 0.5f));
  RST_CHECK(Near(buf[2], -0.25f));
  RST_CHECK(Near(buf[4], 0.1f));
}

RST_CASE(effects, panner) {
  PannerEffect p;
  p.SetAzimuth(Pi / 2.0f); // строго справа
  float buf[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
  p.Process(buf, 4, 2, 48000);
  RST_CHECK(Near(buf[0], 0.0f, 1e-3f));
  RST_CHECK(Near(buf[1], 1.0f, 1e-3f));
  p.SetAzimuth(0.0f);
  for (int i = 0; i < 8; ++i) buf[i] = 1.0f;
  p.Process(buf, 4, 2, 48000);
  RST_CHECK(Near(buf[0], 0.70710678f, 1e-3f));
  RST_CHECK(Near(buf[1], 0.70710678f, 1e-3f));
}

RST_CASE(effects, lowpass_occlusion) {
  LowPassEffect lp;
  lp.cutoff = 500.0f;
  float buf[4096 * 2];
  for (int i = 0; i < 4096; ++i) {
    const float s = __builtin_sinf(2.0f * Pi * 10000.0f * i / 48000.0f);
    buf[i * 2] = s;
    buf[i * 2 + 1] = s;
  }
  lp.Process(buf, 4096, 2, 48000);
  const float rms = Tests::Rms(buf + 2048 * 2, 2048, 2, 0);
  RST_CHECK(rms < 0.05f); // 10 кГц через 500 Гц LP почти исчез
}

RST_CASE(effects, chain_order) {
  GainEffect g(0.5f);
  PannerEffect p;
  p.SetAzimuth(Pi / 2.0f);
  EffectChain chain;
  chain.Add(&g);
  chain.Add(&p);
  float buf[4] = { 1, 1, 1, 1 };
  chain.Process(buf, 2, 2, 48000);
  // gain → panner: L = 0, R = 0.5.
  RST_CHECK(Near(buf[0], 0.0f, 1e-3f));
  RST_CHECK(Near(buf[1], 0.5f, 1e-3f));
}

RST_CASE(effects, reverb_send) {
  ReverbEffect rev;
  rev.room_size = 0.85f;
  rev.wet = 1.0f;
  rev.dry = 0.0f;
  float buf[48000 * 2] = { 0 };
  buf[0] = 1.0f;
  buf[1] = 1.0f;
  rev.Process(buf, 48000, 2, 48000);
  RST_CHECK(Near(buf[2], 0.0f)); // сразу после импульса — задержки comb
  const float tail = Tests::Rms(buf + 3000 * 2, 4800, 2, 0);
  RST_CHECK(tail > 1e-4f);
}

RST_CASE(effects, hrtf_direction) {
  HrtfEffect h;
  h.SetDirection(Pi / 2.0f, 0.0f);
  float buf[4096 * 2];
  for (int i = 0; i < 4096; ++i) {
    const float s = __builtin_sinf(2.0f * Pi * 3000.0f * i / 48000.0f);
    buf[i * 2] = s;
    buf[i * 2 + 1] = s;
  }
  h.Process(buf, 4096, 2, 48000);
  const float l = Tests::Rms(buf + 2048 * 2, 2048, 2, 0);
  const float r = Tests::Rms(buf + 2048 * 2, 2048, 2, 1);
  RST_CHECK(r > l * 1.5f);
}

RST_CASE(effects, disabled_passthrough) {
  GainEffect g(0.0f);
  g.enabled = false;
  EffectChain chain;
  chain.Add(&g);
  float buf[4] = { 0.3f, -0.3f, 0.7f, -0.7f };
  chain.Process(buf, 2, 2, 48000);
  RST_CHECK(Near(buf[0], 0.3f));
  RST_CHECK(Near(buf[3], -0.7f));
}