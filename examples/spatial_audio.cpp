/**
 * @file
 * @brief Пример Sound: объёмный звук — панорама, затухание по расстоянию,
 * Доплер, окклюзия (low-pass) и HRTF-бинаурал. Источники GameSound в
 * AudioScene, слушатель в начале координат.
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wsound.rgset" | ./bin/rgcmd
 *   echo "$PWD/spatial_audio.rgset" | ./bin/rgcmd
 * Запуск: ./spatial_audio [--periods=N] [--device=NAME] [--check]
 *   --check: offline-замеры (панорама L/R, затухание, HRTF, окклюзия,
 *   Доплер) с проверками; --device=null — headless-орбита через ALSA null.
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

  const S::AudioClip tone = C::MakeSine(48000, 1000.0f, 16384, 0.5f);
  const S::AudioClip beep = C::MakeSine(48000, 440.0f, 16384, 0.5f);
  const S::AudioClip hiss = C::MakeSine(48000, 10000.0f, 16384, 0.5f);

  S::AudioScene scene;
  scene.Init(48000, 256);
  S::GameSound* gs = new S::GameSound(&tone);
  gs->loop = true;
  gs->spatial = true;
  scene.Add(gs);
  gs->Play();

  K::Array<float> buf;
  buf.resize(2048 * 2);

  /// Замер: установить параметры, синхронизировать, отрендерить 2048 кадров.
  auto Measure = [&](const S::AudioClip* clip, K::vec3<float> pos,
                     K::vec3<float> vel, bool hrtf, float occlusion,
                     float& rms_l, float& rms_r) {
    gs->SetClip(clip);
    gs->loop = true;
    gs->spatial = true;
    gs->position = pos;
    gs->velocity = vel;
    gs->hrtf = hrtf;
    gs->occlusion = occlusion;
    if (!gs->IsPlaying()) gs->Play();
    scene.Update(1.0f / 60.0f);
    scene.Mix(buf.data(), 2048);
    rms_l = C::Rms(buf.data(), 2048, 0);
    rms_r = C::Rms(buf.data(), 2048, 1);
  };

  if (args.check) {
    float l = 0, r = 0;
    bool ok = true;

    // 1. Панорама: источник слева → L громче R.
    Measure(&tone, K::vec3<float>(-5, 0, 0), K::vec3<float>(0, 0, 0), false, 0, l, r);
    const bool pan_left = l > r * 2.0f;
    rg_cout << "spatial_audio: pan left  L=" << to_string(l).c_str()
            << " R=" << to_string(r).c_str() << " " << (pan_left ? "OK" : "FAIL") << "\n";
    ok = ok && pan_left;

    // 2. Панорама: источник справа → R громче L.
    Measure(&tone, K::vec3<float>(5, 0, 0), K::vec3<float>(0, 0, 0), false, 0, l, r);
    const bool pan_right = r > l * 2.0f;
    rg_cout << "spatial_audio: pan right L=" << to_string(l).c_str()
            << " R=" << to_string(r).c_str() << " " << (pan_right ? "OK" : "FAIL") << "\n";
    ok = ok && pan_right;

    // 3. Затухание: близкий источник громче далёкого.
    float near_l = 0, near_r = 0, far_l = 0, far_r = 0;
    Measure(&tone, K::vec3<float>(0, 0, -1), K::vec3<float>(0, 0, 0), false, 0, near_l, near_r);
    Measure(&tone, K::vec3<float>(0, 0, -40), K::vec3<float>(0, 0, 0), false, 0, far_l, far_r);
    const bool atten = near_l > far_l * 2.0f;
    rg_cout << "spatial_audio: attenuation near=" << to_string(near_l).c_str()
            << " far=" << to_string(far_l).c_str() << " " << (atten ? "OK" : "FAIL") << "\n";
    ok = ok && atten;

    // 4. HRTF: источник справа → правое ухо громче (бинаурал).
    Measure(&tone, K::vec3<float>(5, 0, 0), K::vec3<float>(0, 0, 0), true, 0, l, r);
    const bool hrtf = r > l * 1.3f;
    rg_cout << "spatial_audio: hrtf right L=" << to_string(l).c_str()
            << " R=" << to_string(r).c_str() << " " << (hrtf ? "OK" : "FAIL") << "\n";
    ok = ok && hrtf;

    // 5. Окклюзия: «за стеной» ВЧ сильно глушится.
    float open_l = 0, open_r = 0, occ_l = 0, occ_r = 0;
    Measure(&hiss, K::vec3<float>(0, 0, -2), K::vec3<float>(0, 0, 0), false, 0, open_l, open_r);
    Measure(&hiss, K::vec3<float>(0, 0, -2), K::vec3<float>(0, 0, 0), false, 1, occ_l, occ_r);
    const bool occl = occ_l < open_l * 0.3f;
    rg_cout << "spatial_audio: occlusion open=" << to_string(open_l).c_str()
            << " occluded=" << to_string(occ_l).c_str() << " " << (occl ? "OK" : "FAIL") << "\n";
    ok = ok && occl;

    // 6. Доплер: источник летит к слушателю → частота выше (440 → ~482 Гц).
    Measure(&beep, K::vec3<float>(0, 0, -5), K::vec3<float>(0, 0, 30), false, 0, l, r);
    const float g440 = C::Goertzel(buf.data(), 2048, 0, 440, 48000);
    const float g482 = C::Goertzel(buf.data(), 2048, 0, 482, 48000);
    const bool doppler = g482 > g440 * 1.2f;
    rg_cout << "spatial_audio: doppler g440=" << to_string(g440).c_str()
            << " g482=" << to_string(g482).c_str() << " " << (doppler ? "OK" : "FAIL") << "\n";
    ok = ok && doppler;

    rg_cout << "spatial_audio: --check " << (ok ? "OK" : "FAILED") << "\n";
    return ok ? 0 : 1;
  }

  // Device-режим: орбита источника вокруг слушателя с HRTF.
  bool device_mode = false;
  S::DeviceInitParams p;
  p.device_name = args.device;
  p.sample_rate = 48000;
  p.period_frames = 256;
  p.periods = 4;
  if (scene.InitDevice(S::DefaultApi(), p)) device_mode = true;
  else {
    rg_cout << "spatial_audio: device unavailable, falling back to offline\n";
    scene.Init(48000, 256);
  }
  gs->hrtf = true;

  const uint32_t period = 256;
  float t = 0;
  long rendered = 0;
  K::Array<float> pbuf;
  pbuf.resize(period * 2);
  while (rendered < args.periods) {
    gs->position = K::vec3<float>(5.0f * __builtin_cosf(t), 0, 5.0f * __builtin_sinf(t));
    gs->velocity = K::vec3<float>(-5.0f * __builtin_sinf(t), 0, 5.0f * __builtin_cosf(t));
    scene.Update(1.0f / 60.0f);
    if (!device_mode) scene.Mix(pbuf.data(), period);
    else C::WaitPeriod(period, 48000);
    t += period / 48000.0f;
    ++rendered;
  }
  if (device_mode) scene.ShutdownDevice();
  rg_cout << "spatial_audio: " << to_string(rendered).c_str()
          << " period(s) rendered (" << (device_mode ? "device" : "offline") << ")\n";
  return 0;
}