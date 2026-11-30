/**
 * @file
 * @brief Пример Sound: профессиональная работа со звуком через ProSound —
 * ручная подача синтезированных буферов в SPSC-кольцо, sample-accurate
 * отложенный старт (SetStartDelay), счётчик нехватки данных (Underruns),
 * аддитивный синтез тембра.
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wsound.rgset" | ./bin/rgcmd
 *   echo "$PWD/pro_sound.rgset" | ./bin/rgcmd
 * Запуск: ./pro_sound [--periods=N] [--device=NAME] [--check]
 *   --check: offline-проверки расписания, underrun и аддитивного тембра;
 *   --device=null — headless-синтез через ALSA null-плагин.
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include "sound_common.hpp"

namespace {
  namespace K = Rinegine::Kernel;
  namespace S = Rinegine::Sound;
  namespace C = sound_common;
}

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;
  Debug::no_close();
  Debug::open_shell(false);

  const C::Args args = C::ParseArgs();

  S::AudioScene scene;
  scene.Init(48000, 256);
  K::Array<float> buf;
  buf.resize(256 * 2);

  if (args.check) {
    bool ok = true;

    // 1. Расписание: первые 256 кадров тишина, затем тон.
    S::ProSound* sched = new S::ProSound();
    sched->Init(8192, 48000, 1);
    sched->SetStartDelay(256);
    scene.Add(sched);
    sched->Play();
    const S::AudioClip tone = C::MakeSine(48000, 880.0f, 1024, 0.4f);
    sched->Push(tone.samples.data(), 1024);
    scene.Mix(buf.data(), 256);
    const float delay_rms = C::Rms(buf.data(), 256, 0);
    scene.Mix(buf.data(), 256);
    const float tone_rms = C::Rms(buf.data(), 256, 0);
    const bool sched_ok = delay_rms < 0.001f && tone_rms > 0.05f;
    rg_cout << "pro_sound: schedule delay_rms=" << to_string(delay_rms).c_str()
            << " tone_rms=" << to_string(tone_rms).c_str()
            << " " << (sched_ok ? "OK" : "FAIL") << "\n";
    ok = ok && sched_ok;
    sched->Stop(); // изолируем следующий замер

    // 2. Underrun: голос запущен, данных нет → тишина + счётчик.
    S::ProSound* under = new S::ProSound();
    under->Init(4096, 48000, 1);
    scene.Add(under);
    under->Play();
    scene.Mix(buf.data(), 256);
    const float under_rms = C::Rms(buf.data(), 256, 0);
    const uint64_t underruns = under->Underruns();
    const bool under_ok = under_rms < 0.001f && underruns > 0;
    rg_cout << "pro_sound: underrun rms=" << to_string(under_rms).c_str()
            << " underruns=" << to_string(underruns).c_str()
            << " " << (under_ok ? "OK" : "FAIL") << "\n";
    ok = ok && under_ok;
    under->Stop(); // изолируем следующий замер

    // 3. Аддитивный тембр: сумма гармоник подаётся вручную.
    S::ProSound* add = new S::ProSound();
    add->Init(8192, 48000, 1);
    scene.Add(add);
    add->Play();
    const S::AudioClip timbre = C::MakeAdditive(48000, 220.0f, 2048, 0.3f, 5);
    add->Push(timbre.samples.data(), 2048);
    scene.Mix(buf.data(), 256);
    const float add_rms = C::Rms(buf.data(), 256, 0);
    const bool add_ok = add_rms > 0.03f;
    rg_cout << "pro_sound: additive rms=" << to_string(add_rms).c_str()
            << " " << (add_ok ? "OK" : "FAIL") << "\n";
    ok = ok && add_ok;

    rg_cout << "pro_sound: --check " << (ok ? "OK" : "FAILED") << "\n";
    return ok ? 0 : 1;
  }

  // Device-режим: непрерывный синтез синуса порциями по периоду.
  S::ProSound* pro = new S::ProSound();
  pro->Init(8192, 48000, 1);
  scene.Add(pro);
  pro->Play();

  bool device_mode = false;
  S::DeviceInitParams p;
  p.device_name = args.device;
  p.sample_rate = 48000;
  p.period_frames = 256;
  p.periods = 4;
  if (scene.InitDevice(S::DefaultApi(), p)) device_mode = true;
  else {
    rg_cout << "pro_sound: device unavailable, falling back to offline\n";
    scene.Init(48000, 256);
  }

  const uint32_t period = 256;
  K::Array<float> feed;
  feed.resize(period);
  K::Array<float> pbuf;
  pbuf.resize(period * 2);
  float t = 0;
  long rendered = 0;
  while (rendered < args.periods) {
    for (uint32_t i = 0; i < period; ++i)
      feed[i] = 0.3f * __builtin_sinf(2.0f * S::Pi * 440.0f * (t * 48000.0f + i) / 48000.0f);
    pro->Push(feed.data(), period);
    scene.Update(1.0f / 60.0f);
    if (!device_mode) scene.Mix(pbuf.data(), period);
    else C::WaitPeriod(period, 48000);
    t += period / 48000.0f;
    ++rendered;
  }
  if (device_mode) scene.ShutdownDevice();
  rg_cout << "pro_sound: " << to_string(rendered).c_str()
          << " period(s) rendered (" << (device_mode ? "device" : "offline")
          << "), underruns=" << to_string(pro->Underruns()).c_str() << "\n";
  return 0;
}