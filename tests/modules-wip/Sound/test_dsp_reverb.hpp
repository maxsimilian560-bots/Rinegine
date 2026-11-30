/**
 * @file
 * @brief Тесты реверба Шрёдера: хвост, затухание, стабильность, dry/wet,
 * стерео-разброс.
 */

RST_CASE(dsp_reverb, impulse_tail) {
  SchroederReverb rev;
  rev.Init(48000.0f, 0.84f, 0.2f, 1.0f, 0.0f); // только wet
  float buf[48000] = { 0 };
  buf[0] = 1.0f;
  rev.Process(buf, 48000, 1);
  // Первые сэмплы — тишина (задержки comb), хвост появляется позже.
  RST_CHECK(Near(buf[1], 0.0f));
  const float early = Tests::Rms(buf + 1500, 4800, 1, 0);   // ~30..130 мс
  const float late = Tests::Rms(buf + 24000, 4800, 1, 0);  // ~500..600 мс
  RST_CHECK(early > 1e-4f);
  RST_CHECK(late < early); // хвост затухает
}

RST_CASE(dsp_reverb, stability) {
  SchroederReverb rev;
  rev.Init(48000.0f, 0.95f, 0.1f, 1.0f, 1.0f);
  static float buf[48000 * 2];
  uint32_t lcg = 777;
  for (int i = 0; i < 48000 * 2; ++i) {
    lcg = lcg * 1664525u + 1013904223u;
    buf[i] = static_cast<float>(lcg >> 8) / 8388608.0f - 1.0f;
  }
  rev.Process(buf, 48000, 2);
  bool bounded = true;
  for (int i = 0; i < 48000 * 2; ++i) {
    if (!(buf[i] > -10.0f && buf[i] < 10.0f)) bounded = false;
  }
  RST_CHECK(bounded);
}

RST_CASE(dsp_reverb, dry_wet) {
  SchroederReverb rev;
  rev.Init(48000.0f, 0.84f, 0.2f, 0.0f, 1.0f); // только dry
  float buf[256];
  for (int i = 0; i < 256; ++i) buf[i] = 0.3f;
  rev.Process(buf, 256, 1);
  bool passthrough = true;
  for (int i = 0; i < 256; ++i)
    if (!Near(buf[i], 0.3f)) passthrough = false;
  RST_CHECK(passthrough);

  SchroederReverb wet;
  wet.Init(48000.0f, 0.84f, 0.2f, 1.0f, 0.0f);
  float impulse[64] = { 0 };
  impulse[0] = 1.0f;
  wet.Process(impulse, 64, 1);
  // Первый сэмпл чистого wet = 0 (минимальная задержка comb ~29 мс).
  RST_CHECK(Near(impulse[0], 0.0f));
}

RST_CASE(dsp_reverb, stereo_spread) {
  SchroederReverb rev;
  rev.Init(48000.0f, 0.84f, 0.2f, 1.0f, 0.0f);
  float buf[4800 * 2] = { 0 };
  buf[0] = 1.0f;
  buf[1] = 1.0f;
  rev.Process(buf, 4800, 2);
  // Стерео-разброс задержек: каналы не идентичны.
  bool differs = false;
  for (int i = 1500; i < 4800; ++i)
    if (!Near(buf[i * 2], buf[i * 2 + 1], 1e-6f)) differs = true;
  RST_CHECK(differs);
}