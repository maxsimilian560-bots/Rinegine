#pragma once
/**
 * @file
 * @brief Тесты внешних HRTF-датасетов: формат RGHR (parse/load), свёртка,
 * интерполяция направлений, ресемплинг, fallback на параметрическую модель,
 * обёртка HrtfDatasetEffect.
 */

namespace Rinegine::Sound::Tests {

  /// Сборка датасета RGHR: 2 направления (±pi/2), HRIR len=4.
  /// Источник справа: правое ухо опережает (R[0]=1), левое запаздывает (L[2]=1).
  inline Kernel::Array<uint8_t> BuildTestHrtf(uint32_t rate = 48000) {
    Kernel::Array<uint8_t> v;
    PutTag(v, "RGHR");
    PutU32(v, 1);
    PutU32(v, rate);
    PutU32(v, 2);
    PutU32(v, 4);
    // az = +pi/2
    PutF32(v, Pi / 2.0f); PutF32(v, 0.0f);
    const float right_l[4] = { 0, 0, 1, 0 };
    const float right_r[4] = { 1, 0, 0, 0 };
    for (int k = 0; k < 4; ++k) { PutF32(v, right_l[k]); PutF32(v, right_r[k]); }
    // az = -pi/2
    PutF32(v, -Pi / 2.0f); PutF32(v, 0.0f);
    for (int k = 0; k < 4; ++k) { PutF32(v, right_r[k]); PutF32(v, right_l[k]); }
    return v;
  }

} // namespace Rinegine::Sound::Tests

RST_CASE(hrtf_dataset, parse_valid) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf();
  HrtfDataset d;
  RST_REQUIRE(d.Parse(bytes.data(), bytes.size()));
  RST_CHECK(d.count() == 2);
  RST_CHECK(d.sample_rate() == 48000);
  RST_CHECK(d.hrir_len() == 4);
  RST_CHECK(!d.Empty());
  const HrtfEntry& e0 = d.at(0);
  RST_CHECK(Near(e0.azimuth, Pi / 2.0f));
  RST_CHECK(Near(d.at(1).azimuth, -Pi / 2.0f));
  RST_CHECK(Near(d.at(0).hrir[2 * 2], 1.0f)); // L[2]
  RST_CHECK(Near(d.at(0).hrir[0 * 2 + 1], 1.0f)); // R[0]
}

RST_CASE(hrtf_dataset, parse_invalid) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf();
  HrtfDataset d;
  RST_CHECK(!d.Parse(bytes.data(), 10));        // обрезан
  bytes[0] = 'X';
  RST_CHECK(!d.Parse(bytes.data(), bytes.size())); // битая магия
  bytes[0] = 'R';
  bytes[4] = 2;                                  // версия 2
  RST_CHECK(!d.Parse(bytes.data(), bytes.size()));
  Kernel::Array<uint8_t> empty;
  RST_CHECK(!d.Parse(empty.data(), 0));
}

RST_CASE(hrtf_dataset, load_file) {
  Kernel::create_folder(Kernel::String(".rgs_tmp"));
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf();
  RST_REQUIRE(Tests::WriteTestFile(".rgs_tmp/hrtf.rghr", bytes));
  HrtfDataset d;
  RST_REQUIRE(d.Load(Kernel::String(".rgs_tmp/hrtf.rghr")));
  RST_CHECK(d.count() == 2);
  HrtfDataset missing;
  RST_CHECK(!missing.Load(Kernel::String(".rgs_tmp/no_such_hrtf.rghr")));
  Kernel::remove_folder(Kernel::String(".rgs_tmp/hrtf.rghr"));
}

RST_CASE(hrtf_dataset, convolution_right) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf();
  HrtfDataset d;
  RST_REQUIRE(d.Parse(bytes.data(), bytes.size()));
  DatasetHrtf h;
  h.dataset = &d;
  h.Init(48000.0f);
  RST_REQUIRE(h.ready);
  h.SetDirection(Pi / 2.0f, 0.0f);
  float buf[16 * 2] = { 0 };
  buf[0] = 1; buf[1] = 1;
  h.Process(buf, 16, 2);
  RST_CHECK(Near(buf[0 * 2 + 1], 1.0f, 1e-3f)); // R: без задержки
  RST_CHECK(Near(buf[2 * 2], 1.0f, 1e-3f));     // L: +2 сэмпла
  RST_CHECK(Near(buf[0 * 2], 0.0f, 1e-3f));
  RST_CHECK(Near(buf[1 * 2 + 1], 0.0f, 1e-3f));
}

RST_CASE(hrtf_dataset, interpolation_center) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf();
  HrtfDataset d;
  RST_REQUIRE(d.Parse(bytes.data(), bytes.size()));
  DatasetHrtf h;
  h.dataset = &d;
  h.Init(48000.0f);
  h.SetDirection(0.0f, 0.0f); // равноудалён от ±pi/2 → веса 0.5/0.5
  float buf[16 * 2] = { 0 };
  buf[0] = 1; buf[1] = 1;
  h.Process(buf, 16, 2);
  RST_CHECK(Near(buf[0], 0.5f, 1e-3f));
  RST_CHECK(Near(buf[1], 0.5f, 1e-3f));
  RST_CHECK(Near(buf[2 * 2], 0.5f, 1e-3f));
  RST_CHECK(Near(buf[2 * 2 + 1], 0.5f, 1e-3f));
}

RST_CASE(hrtf_dataset, fallback_parametric) {
  DatasetHrtf h; // датасет не задан
  h.Init(48000.0f);
  RST_CHECK(!h.ready);
  h.SetDirection(Pi / 2.0f, 0.0f);
  float buf[64 * 2] = { 0 };
  buf[0] = 1; buf[1] = 1;
  h.Process(buf, 64, 2);
  ParametricHrtf p;
  p.Init(48000.0f);
  p.SetDirection(Pi / 2.0f, 0.0f);
  float ref[64 * 2] = { 0 };
  ref[0] = 1; ref[1] = 1;
  p.Process(ref, 64, 2);
  bool same = true, nonzero = false;
  for (int i = 0; i < 64 * 2; ++i) {
    if (!Near(buf[i], ref[i], 1e-4f)) same = false;
    if (buf[i] > 1e-4f || buf[i] < -1e-4f) nonzero = true;
  }
  RST_CHECK(same);    // идентично параметрической модели
  RST_CHECK(nonzero);
}

RST_CASE(hrtf_dataset, resample_to_device_rate) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf(24000);
  HrtfDataset d;
  RST_REQUIRE(d.Parse(bytes.data(), bytes.size()));
  DatasetHrtf h;
  h.dataset = &d;
  h.Init(48000.0f); // HRIR растягивается ×2: L-пик на 4-м сэмпле
  h.SetDirection(Pi / 2.0f, 0.0f);
  float buf[32 * 2] = { 0 };
  buf[0] = 1; buf[1] = 1;
  h.Process(buf, 32, 2);
  RST_CHECK(Near(buf[0 * 2 + 1], 1.0f, 1e-3f));
  RST_CHECK(Near(buf[4 * 2], 1.0f, 1e-3f));
}

RST_CASE(hrtf_dataset, effect_wrapper) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestHrtf();
  HrtfDataset d;
  RST_REQUIRE(d.Parse(bytes.data(), bytes.size()));
  HrtfDatasetEffect fx;
  fx.dataset = &d;
  fx.SetDirection(Pi / 2.0f, 0.0f);
  float buf[16 * 2] = { 0 };
  buf[0] = 1; buf[1] = 1;
  fx.Process(buf, 16, 2, 48000);
  RST_CHECK(Near(buf[1], 1.0f, 1e-3f));
  RST_CHECK(Near(buf[2 * 2], 1.0f, 1e-3f));
  // Без датасета — fallback, не падает.
  HrtfDatasetEffect fx2;
  float buf2[16 * 2] = { 0 };
  buf2[0] = 1; buf2[1] = 1;
  fx2.Process(buf2, 16, 2, 48000);
  RST_CHECK(buf2[0] != 1.0f || buf2[1] != 1.0f); // обработано моделью
}