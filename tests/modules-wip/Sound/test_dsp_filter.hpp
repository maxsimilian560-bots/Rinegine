/**
 * @file
 * @brief Тесты фильтров: биквад LP/HP, однополюсный, линия задержки.
 */

RST_CASE(dsp_filter, biquad_lowpass_dc) {
  Biquad f = Biquad::LowPass(48000.0f, 1000.0f);
  float buf[512];
  for (int i = 0; i < 512; ++i) buf[i] = 1.0f;
  f.Process(buf, 512, 1);
  // DC-усиление LP = 1: хвост сходится к единице.
  RST_CHECK(Near(buf[511], 1.0f, 1e-3f));
  RST_CHECK(Near(buf[400], 1.0f, 1e-2f));
}

RST_CASE(dsp_filter, biquad_lowpass_high_freq) {
  const float rate = 48000.0f;
  Biquad f = Biquad::LowPass(rate, 500.0f);
  float buf[4096];
  for (int i = 0; i < 4096; ++i)
    buf[i] = __builtin_sinf(2.0f * Pi * 10000.0f * i / rate);
  const float in_rms = Tests::Rms(buf, 4096, 1, 0);
  f.Process(buf, 4096, 1);
  // После установления (последние 2048) 10 кГц сильно подавлен.
  const float out_rms = Tests::Rms(buf + 2048, 2048, 1, 0);
  RST_CHECK(out_rms < in_rms * 0.05f);
}

RST_CASE(dsp_filter, biquad_highpass_dc) {
  Biquad f = Biquad::HighPass(48000.0f, 1000.0f);
  float buf[512];
  for (int i = 0; i < 512; ++i) buf[i] = 1.0f;
  f.Process(buf, 512, 1);
  RST_CHECK(Near(buf[511], 0.0f, 1e-3f));
}

RST_CASE(dsp_filter, onepole_step) {
  OnePole f;
  f.SetCutoff(48000.0f, 1000.0f);
  float buf[2048];
  for (int i = 0; i < 2048; ++i) buf[i] = 1.0f;
  f.Process(buf, 2048, 1);
  RST_CHECK(Near(buf[2047], 1.0f, 1e-2f));
  // Монотонный шаг без выбросов.
  bool monotone = true;
  for (int i = 1; i < 2048; ++i)
    if (buf[i] < buf[i - 1] - 1e-6f || buf[i] > 1.0f + 1e-6f) monotone = false;
  RST_CHECK(monotone);
}

RST_CASE(dsp_filter, delay_line_integer) {
  DelayLine d;
  d.Init(64);
  float impulse[8] = { 1, 0, 0, 0, 0, 0, 0, 0 };
  d.Write(impulse, 8);
  // Импульс записан 8 шагов назад: задержка 7 сэмплов (Read(7) = 8-й сэмпл).
  RST_CHECK(Near(d.Read(7.0f), 1.0f));
  RST_CHECK(Near(d.Read(0.0f), 0.0f));
  RST_CHECK(Near(d.Read(6.0f), 0.0f));
}

RST_CASE(dsp_filter, delay_line_fractional) {
  DelayLine d;
  d.Init(64);
  float ramp[16];
  for (int i = 0; i < 16; ++i) ramp[i] = static_cast<float>(i);
  d.Write(ramp, 16);
  // Последний записанный = 15 (задержка 0 → Read(0)); задержка 1.5 → 13.5.
  RST_CHECK(Near(d.Read(0.0f), 15.0f));
  RST_CHECK(Near(d.Read(1.5f), 13.5f, 1e-3f));
  RST_CHECK(Near(d.Read(2.25f), 12.75f, 1e-3f));
}