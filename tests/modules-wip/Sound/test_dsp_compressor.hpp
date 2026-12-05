#pragma once
/**
 * @file
 * @brief Тесты компрессора: порог/степень, makeup, атака/восстановление,
 * связанный стерео-детектор, обёртка CompressorEffect.
 */

RST_CASE(dsp_compressor, below_threshold_untouched) {
  Compressor comp;
  comp.Init(48000.0f, -12.0f, 4.0f, 1.0f, 20.0f, 0.0f);
  Kernel::Array<float> buf;
  buf.resize(4800 * 2);
  for (uint32_t i = 0; i < 4800; ++i) {
    const float s = 0.1f * __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    buf[i * 2] = s; buf[i * 2 + 1] = s;
  }
  comp.Process(buf.data(), 4800, 2);
  const float rms = Tests::Rms(buf.data() + 2400 * 2, 2400, 2, 0);
  RST_CHECK(Near(rms, 0.1f * 0.70710678f, 0.005f)); // -20 dBFS < порога
  RST_CHECK(Near(comp.GainReductionDb(), 0.0f));
}

RST_CASE(dsp_compressor, gain_reduction_math) {
  Compressor comp;
  comp.Init(48000.0f, -12.0f, 4.0f, 0.5f, 20.0f, 0.0f);
  Kernel::Array<float> buf;
  buf.resize(24000 * 2);
  for (uint32_t i = 0; i < 24000; ++i) {
    const float s = 0.9f * __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    buf[i * 2] = s; buf[i * 2 + 1] = s;
  }
  comp.Process(buf.data(), 24000, 2);
  // Пик 0.9 ≈ -0.92 dB; превышение ~11.08 dB; сжатие 4:1 → -8.31 dB.
  RST_CHECK(comp.GainReductionDb() < -7.5f && comp.GainReductionDb() > -9.5f);
  const float rms = Tests::Rms(buf.data() + 12000 * 2, 12000, 2, 0);
  const float expected = 0.9f * 0.70710678f * DbToGain(comp.GainReductionDb());
  RST_CHECK(Near(rms, expected, expected * 0.1f));
}

RST_CASE(dsp_compressor, makeup_restores_level) {
  Compressor comp;
  comp.Init(48000.0f, -12.0f, 4.0f, 0.5f, 20.0f, 8.3f);
  Kernel::Array<float> buf;
  buf.resize(24000 * 2);
  for (uint32_t i = 0; i < 24000; ++i) {
    const float s = 0.9f * __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    buf[i * 2] = s; buf[i * 2 + 1] = s;
  }
  comp.Process(buf.data(), 24000, 2);
  const float rms = Tests::Rms(buf.data() + 12000 * 2, 12000, 2, 0);
  RST_CHECK(Near(rms, 0.9f * 0.70710678f, 0.05f)); // makeup компенсирует
}

RST_CASE(dsp_compressor, release_recovers) {
  Compressor comp;
  comp.Init(48000.0f, -12.0f, 4.0f, 0.5f, 10.0f, 0.0f);
  Kernel::Array<float> loud;
  loud.resize(9600 * 2);
  for (uint32_t i = 0; i < 9600; ++i) {
    const float s = 0.9f * __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    loud[i * 2] = s; loud[i * 2 + 1] = s;
  }
  comp.Process(loud.data(), 9600, 2);
  RST_CHECK(comp.GainReductionDb() < -5.0f);
  Kernel::Array<float> quiet;
  quiet.resize(24000 * 2);
  for (size_t i = 0; i < quiet.size(); ++i) quiet[i] = 0;
  comp.Process(quiet.data(), 24000, 2);
  RST_CHECK(Near(comp.GainReductionDb(), 0.0f, 0.5f)); // огибающая восстановилась
}

RST_CASE(dsp_compressor, stereo_linked) {
  Compressor comp;
  comp.Init(48000.0f, -12.0f, 4.0f, 0.5f, 20.0f, 0.0f);
  Kernel::Array<float> buf;
  buf.resize(9600 * 2);
  for (uint32_t i = 0; i < 9600; ++i) {
    buf[i * 2] = 0.9f;      // громкий L
    buf[i * 2 + 1] = 0.05f; // тихий R
  }
  comp.Process(buf.data(), 9600, 2);
  // Детектор по максимуму: R ослаблен тем же коэффициентом, что и L.
  const float gl = buf[9000 * 2] / 0.9f;
  const float gr = buf[9000 * 2 + 1] / 0.05f;
  RST_CHECK(Near(gl, gr, 1e-3f));
  RST_CHECK(gl < 0.6f);
}

RST_CASE(dsp_compressor, effect_wrapper) {
  CompressorEffect fx;
  fx.threshold_db = -12.0f;
  fx.ratio = 4.0f;
  fx.attack_ms = 0.5f;
  fx.release_ms = 20.0f;
  Kernel::Array<float> buf;
  buf.resize(9600 * 2);
  for (uint32_t i = 0; i < 9600; ++i) {
    const float s = 0.9f * __builtin_sinf(2.0f * Pi * 1000.0f * i / 48000.0f);
    buf[i * 2] = s; buf[i * 2 + 1] = s;
  }
  fx.Process(buf.data(), 9600, 2, 48000);
  RST_CHECK(fx.GainReductionDb() < -5.0f);
  const float rms = Tests::Rms(buf.data() + 4800 * 2, 4800, 2, 0);
  RST_CHECK(rms < 0.4f);
}