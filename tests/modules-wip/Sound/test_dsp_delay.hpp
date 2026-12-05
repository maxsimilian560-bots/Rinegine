#pragma once
/**
 * @file
 * @brief Тесты задержек: Echo (тайминг/обратная связь/wet-dry) и
 * Chorus (модулируемая задержка, стерео-сдвиг фазы LFO).
 */

RST_CASE(dsp_delay, echo_impulse_timing) {
  Echo echo;
  echo.Init(48000.0f, 10.0f, 0.5f, 1.0f, 0.0f); // 480 сэмплов, wet-only
  Kernel::Array<float> buf;
  buf.resize(2048 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  buf[0] = 1; buf[1] = 1;
  echo.Process(buf.data(), 2048, 2);
  RST_CHECK(Near(buf[0], 0.0f));            // dry = 0
  RST_CHECK(Near(buf[480 * 2], 1.0f, 1e-3f));   // первое эхо ровно через 10 мс
  RST_CHECK(Near(buf[960 * 2], 0.5f, 1e-3f));   // второе — feedback 0.5
  RST_CHECK(Near(buf[1440 * 2], 0.25f, 1e-3f)); // третье — 0.25
  RST_CHECK(Near(buf[100 * 2], 0.0f));      // между эхо — тишина
}

RST_CASE(dsp_delay, echo_dry_passthrough) {
  Echo echo;
  echo.Init(48000.0f, 10.0f, 0.5f, 0.0f, 1.0f); // dry-only
  float buf[8] = { 1, 1, -0.5f, -0.5f, 0.2f, 0.2f, 0, 0 };
  echo.Process(buf, 4, 2);
  RST_CHECK(Near(buf[0], 1.0f));
  RST_CHECK(Near(buf[2], -0.5f));
  RST_CHECK(Near(buf[4], 0.2f));
}

RST_CASE(dsp_delay, echo_reset) {
  Echo echo;
  echo.Init(48000.0f, 5.0f, 0.5f, 1.0f, 0.0f);
  float buf[512 * 2] = { 0 };
  buf[0] = buf[1] = 1;
  echo.Process(buf, 512, 2);
  echo.Reset();
  for (int i = 0; i < 512 * 2; ++i) buf[i] = 0;
  echo.Process(buf, 512, 2);
  float acc = 0;
  for (int i = 0; i < 512 * 2; ++i) acc += buf[i] < 0 ? -buf[i] : buf[i];
  RST_CHECK(Near(acc, 0.0f)); // после Reset хвостов нет
}

RST_CASE(dsp_delay, chorus_modulated_delay) {
  Chorus chorus;
  chorus.Init(48000.0f, 10.0f, 2.0f, 1.0f, 1.0f, 0.0f);
  Kernel::Array<float> buf;
  buf.resize(1024 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  buf[0] = 1; buf[1] = 1;
  chorus.Process(buf.data(), 1024, 2);
  // До ~8 мс выхода нет; импульс появляется в окне 8..12 мс (LFO).
  float early = 0, late_l = 0, late_r = 0;
  for (uint32_t i = 0; i < 380; ++i)
    early += buf[i * 2] < 0 ? -buf[i * 2] : buf[i * 2];
  for (uint32_t i = 400; i < 560; ++i) {
    const float l = buf[i * 2];
    late_l += l < 0 ? -l : l;
  }
  for (uint32_t i = 540; i < 660; ++i) {
    const float r = buf[i * 2 + 1];
    late_r += r < 0 ? -r : r;
  }
  RST_CHECK(Near(early, 0.0f));
  RST_CHECK(late_l > 0.5f);  // L: фаза 0 → задержка ~10 мс
  RST_CHECK(late_r > 0.5f);  // R: фаза 0.25 → задержка ~12 мс
  // Стерео-разброс: первый ненулевой кадр R позже, чем L.
  uint32_t first_l = 0, first_r = 0;
  for (uint32_t i = 0; i < 1024; ++i) {
    if (first_l == 0 && (buf[i * 2] > 1e-4f || buf[i * 2] < -1e-4f)) first_l = i;
    if (first_r == 0 && (buf[i * 2 + 1] > 1e-4f || buf[i * 2 + 1] < -1e-4f)) first_r = i;
  }
  RST_CHECK(first_l >= 440 && first_l <= 520);
  RST_CHECK(first_r >= 540 && first_r <= 620);
  RST_CHECK(first_r > first_l);
}

RST_CASE(dsp_delay, chorus_dry_mix) {
  Chorus chorus;
  chorus.Init(48000.0f, 15.0f, 3.0f, 0.8f, 0.0f, 1.0f); // dry-only
  float buf[8] = { 1, 1, -0.5f, -0.5f, 0.2f, 0.2f, 0, 0 };
  chorus.Process(buf, 4, 2);
  RST_CHECK(Near(buf[0], 1.0f));
  RST_CHECK(Near(buf[2], -0.5f));
}

RST_CASE(dsp_delay, delay_effect_wrapper) {
  DelayEffect fx;
  fx.time_ms = 10.0f;
  fx.feedback = 0.5f;
  fx.wet = 1.0f;
  fx.dry = 0.0f;
  Kernel::Array<float> buf;
  buf.resize(1024 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  buf[0] = 1; buf[1] = 1;
  fx.Process(buf.data(), 1024, 2, 48000);
  RST_CHECK(Near(buf[480 * 2], 1.0f, 1e-3f));
  RST_CHECK(Near(buf[960 * 2], 0.5f, 1e-3f));
}

RST_CASE(dsp_delay, chorus_compressor_chain) {
  // Цепочка: хорус → компрессор (интеграция с EffectChain).
  ChorusEffect ch;
  ch.wet = 0.5f; ch.dry = 0.5f;
  CompressorEffect comp;
  comp.threshold_db = -20.0f;
  comp.ratio = 4.0f;
  EffectChain chain;
  chain.Add(&ch);
  chain.Add(&comp);
  Kernel::Array<float> buf;
  buf.resize(4800 * 2);
  for (uint32_t i = 0; i < 4800; ++i) {
    const float s = 0.9f * __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    buf[i * 2] = s; buf[i * 2 + 1] = s;
  }
  chain.Process(buf.data(), 4800, 2, 48000);
  const float rms = Tests::Rms(buf.data() + 2400 * 2, 2400, 2, 0);
  RST_CHECK(rms > 0.0f && rms < 0.637f); // тише исходных 0.637 RMS
  RST_CHECK(comp.GainReductionDb() < -1.0f);
}