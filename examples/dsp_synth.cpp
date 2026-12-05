/**
 * @file
 * @brief Пример низкоуровневого DSP и синтеза звука (без std): генерация
 * волн (sine/square/saw), биквад-фильтры (LowPass/HighPass), однополюсный
 * фильтр, линия задержки, реверб Шрёдера, эхо (Echo), хорус (Chorus),
 * компрессор (Compressor). Offline-рендер; --check проверяет, что low-pass
 * гасит высокий тон, high-pass — низкий, а компрессор снижает уровень.
 * Идеологически отдельный пример: синтез + DSP-цепочки.
 *
 * Сборка (из корня фреймворка):
 *   bash tests/modules-wip/Kernel/build.sh && bash tests/modules-wip/Sound/build.sh
 *   echo dsp_synth.rgset | ./bin/rgcmd
 * Запуск: ./dsp_synth [--check]
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>
#include <Rinegine/WIP/Sound>
#include <Rinegine/WIP/Shorts>

namespace K = Rinegine::Kernel;
namespace S = Rinegine::Sound;

namespace {
  constexpr uint32_t kRate = 48000;
  constexpr uint32_t kFrames = 4096;

  enum class Wave { Sine, Square, Saw };

  void Synth(float* buf, Wave w, float freq, float amp) {
    for (uint32_t i = 0; i < kFrames; ++i) {
      const float phase = freq * i / kRate;
      const float frac = phase - static_cast<float>(static_cast<uint32_t>(phase));
      float s = 0;
      switch (w) {
        case Wave::Sine: s = __builtin_sinf(2.0f * S::Pi * phase); break;
        case Wave::Square: s = frac < 0.5f ? 1.0f : -1.0f; break;
        case Wave::Saw: s = 2.0f * frac - 1.0f; break;
      }
      buf[i * 2] = buf[i * 2 + 1] = amp * s;
    }
  }

  float Rms(const float* buf) {
    double acc = 0;
    for (uint32_t i = 0; i < kFrames; ++i) acc += (double)buf[i * 2] * buf[i * 2];
    return static_cast<float>(__builtin_sqrt(acc / kFrames));
  }
}

int K::rg_main() {
  using namespace K;
  Debug::no_close();

  bool check = false;
  for (size_t i = 1; i < Main::Arguments.size(); ++i)
    if (Main::Arguments[i] == "--check") check = true;

  static float hi[kFrames * 2];   // высокий тон 8 кГц
  static float lo[kFrames * 2];   // низкий тон 200 Гц
  Synth(hi, Wave::Sine, 8000.0f, 0.5f);
  Synth(lo, Wave::Sine, 200.0f, 0.5f);
  const float hi_rms = Rms(hi);
  const float lo_rms = Rms(lo);

  // LowPass срез 1 кГц: гасит 8 кГц, пропускает 200 Гц.
  S::Biquad lp = S::Biquad::LowPass(kRate, 1000.0f);
  static float hi_lp[kFrames * 2];
  static float lo_lp[kFrames * 2];
  Algo::copy(hi, hi + kFrames * 2, hi_lp);
  Algo::copy(lo, lo + kFrames * 2, lo_lp);
  lp.Process(hi_lp, kFrames, 2);
  lp.Process(lo_lp, kFrames, 2);
  const float hi_lp_rms = Rms(hi_lp);
  const float lo_lp_rms = Rms(lo_lp);

  // HighPass срез 2 кГц: гасит 200 Гц, пропускает 8 кГц.
  S::Biquad hp = S::Biquad::HighPass(kRate, 2000.0f);
  static float lo_hp[kFrames * 2];
  Algo::copy(lo, lo + kFrames * 2, lo_hp);
  hp.Process(lo_hp, kFrames, 2);
  const float lo_hp_rms = Rms(lo_hp);

  // OnePole + DelayLine + SchroederReverb на square-волне.
  static float sq[kFrames * 2];
  Synth(sq, Wave::Square, 440.0f, 0.3f);
  S::OnePole damp;
  damp.SetCutoff(kRate, 3000.0f);
  damp.Process(sq, kFrames, 2);
  S::SchroederReverb verb;
  verb.Init(kRate, 0.84f, 0.3f, 0.35f, 0.65f);
  verb.Process(sq, kFrames, 2);
  const float sq_rms = Rms(sq);

  // Echo / Chorus / Compressor на чистом тоне 440 Гц.
  static float tone[kFrames * 2];
  Synth(tone, Wave::Sine, 440.0f, 0.5f);
  static float echo_out[kFrames * 2];
  Algo::copy(tone, tone + kFrames * 2, echo_out);
  S::Echo echo;
  echo.Init(kRate, 50.0f, 0.4f, 0.5f, 0.5f);
  echo.Process(echo_out, kFrames, 2);
  const float echo_rms = Rms(echo_out);

  static float chorus_out[kFrames * 2];
  Algo::copy(tone, tone + kFrames * 2, chorus_out);
  S::Chorus chorus;
  chorus.Init(kRate, 15.0f, 3.0f, 0.8f, 0.5f, 0.5f);
  chorus.Process(chorus_out, kFrames, 2);
  const float chorus_rms = Rms(chorus_out);

  static float comp_out[kFrames * 2];
  Synth(comp_out, Wave::Sine, 440.0f, 0.9f);
  const float comp_in_rms = Rms(comp_out);
  S::Compressor comp;
  comp.Init(kRate, -12.0f, 4.0f, 2.0f, 50.0f, 0.0f);
  comp.Process(comp_out, kFrames, 2);
  const float comp_rms = Rms(comp_out);

  rg_cout << "synth RMS: hi(8k)=" << hi_rms << " lo(200)=" << lo_rms << "\n";
  rg_cout << "lowpass@1k: hi=" << hi_lp_rms << " lo=" << lo_lp_rms << "\n";
  rg_cout << "highpass@2k: lo=" << lo_hp_rms << "\n";
  rg_cout << "square+damp+reverb RMS: " << sq_rms << "\n";
  rg_cout << "echo RMS: " << echo_rms << " chorus RMS: " << chorus_rms << "\n";
  rg_cout << "compressor: in=" << comp_in_rms << " out=" << comp_rms
          << " reduction=" << comp.GainReductionDb() << " dB\n";

  // Проверки: low-pass гасит высокий тон (>10x), пропускает низкий (<1.5x);
  // high-pass гасит низкий тон (>3x); реверб/эхо/хорус не убивают сигнал;
  // компрессор снижает уровень громкого тона (порог -12 dB, 4:1).
  const bool lp_ok = hi_lp_rms < hi_rms * 0.1f && lo_lp_rms > lo_rms * 0.6f;
  const bool hp_ok = lo_hp_rms < lo_rms * 0.3f;
  const bool verb_ok = sq_rms > 0.01f;
  const bool echo_ok = echo_rms > 0.01f;
  const bool chorus_ok = chorus_rms > 0.01f;
  const bool comp_ok = comp_rms < comp_in_rms * 0.7f && comp_rms > 0.05f;
  const bool ok = lp_ok && hp_ok && verb_ok && echo_ok && chorus_ok && comp_ok;

  if (check) {
    rg_cout << "check: lowpass=" << (lp_ok ? "OK" : "FAIL")
            << " highpass=" << (hp_ok ? "OK" : "FAIL")
            << " reverb=" << (verb_ok ? "OK" : "FAIL")
            << " echo=" << (echo_ok ? "OK" : "FAIL")
            << " chorus=" << (chorus_ok ? "OK" : "FAIL")
            << " compressor=" << (comp_ok ? "OK" : "FAIL") << "\n";
  }
  rg_cout << (ok ? "dsp_synth: ALL OK\n" : "dsp_synth: FAILURE\n");
  return ok ? 0 : 1;
}
