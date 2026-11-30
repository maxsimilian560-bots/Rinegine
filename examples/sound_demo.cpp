/**
 * @file
 * @brief Пример модуля Sound: 3D-звук без OpenAL. Сцена из сущностей —
 * GameSound (орбитальный бип), Ambient (зональный дрон), Music (стриминг
 * WAV с fade-in), ProSound (ручная подача синуса) — плюс мастер-реверб.
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wsound.rgset" | ./bin/rgcmd
 *   echo "$PWD/sound_demo.rgset" | ./bin/rgcmd
 * Запуск: ./sound_demo [--periods=N] [--device=NAME] [--check]
 *   --check: детерминированный offline-рендер + проверка энергии/панорамы
 *   (устройство не нужно);
 *   --device: ALSA-устройство (по умолчанию "default"; для headless —
 *   "null"). Если устройство не открылось — пример переходит в offline.
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <time.h>
// Sound сам подключает WIP-ядро (цепочка include.hpp).
#include <Rinegine/WIP/Sound>

namespace {

  namespace K = Rinegine::Kernel;
  namespace S = Rinegine::Sound;

  /// Синус-клип (interleaved float).
  S::AudioClip MakeSine(uint32_t rate, float freq, uint32_t frames, float amp) {
    S::AudioClip c;
    c.sample_rate = rate;
    c.channels = 1;
    c.samples.resize(frames);
    for (uint32_t i = 0; i < frames; ++i)
      c.samples[i] = amp * __builtin_sinf(2.0f * S::Pi * freq * i / rate);
    return c;
  }

  /// Записать mono s16 WAV (для стриминга Music).
  bool WriteWav(const K::String& path, const S::AudioClip& clip) {
    const size_t n = clip.samples.size();
    const size_t data_size = n * 2;
    const size_t total = 44 + data_size;
    K::Array<uint8_t> b;
    b.resize(total);
    auto put32 = [&](size_t off, uint32_t v) {
      for (int i = 0; i < 4; ++i) b[off + i] = static_cast<uint8_t>(v >> (8 * i));
    };
    auto put16 = [&](size_t off, uint16_t v) {
      b[off] = static_cast<uint8_t>(v & 0xFF);
      b[off + 1] = static_cast<uint8_t>(v >> 8);
    };
    __builtin_memcpy(b.data(), "RIFF", 4);
    put32(4, static_cast<uint32_t>(total - 8));
    __builtin_memcpy(b.data() + 8, "WAVEfmt ", 8);
    put32(16, 16);
    put16(20, 1);             // PCM
    put16(22, 1);             // mono
    put32(24, clip.sample_rate);
    put32(28, clip.sample_rate * 2);
    put16(32, 2);
    put16(34, 16);
    __builtin_memcpy(b.data() + 36, "data", 4);
    put32(40, static_cast<uint32_t>(data_size));
    K::Array<int16_t> s16;
    s16.resize(n);
    S::FloatToS16(clip.samples.data(), s16.data(), n);
    __builtin_memcpy(b.data() + 44, s16.data(), data_size);

    K::Stream s = K::File::open(path.c_str(),
      K::File::FLAG::WRITE | K::File::FLAG::CREATE |
      K::File::FLAG::TRUNC | K::File::FLAG::BINARY);
    if (K::Flags::has(s.flags, K::STREAM_ERROR)) return false;
    K::StreamResult r = K::File::write_raw(s.handle, b.data(), b.size());
    K::File::close(s.handle);
    return r.ok() && r.bytes == b.size();
  }

  /// RMS канала.
  float Rms(const float* buf, uint32_t frames, uint32_t ch) {
    double acc = 0;
    for (uint32_t i = 0; i < frames; ++i) acc += buf[i * 2 + ch] * buf[i * 2 + ch];
    return static_cast<float>(__builtin_sqrt(acc / frames));
  }

} // namespace

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  Debug::no_close();
  Debug::open_shell(false);

  long periods = 200;
  bool offline_check = false;
  String device_name;
  for (size_t i = 1; i < Main::Arguments.size(); ++i) {
    const String& a = Main::Arguments[i];
    if (a.starts_with("--periods=")) {
      long n = 0;
      for (size_t c = 10; c < a.size(); ++c) {
        if (a[c] < '0' || a[c] > '9') break;
        n = n * 10 + (a[c] - '0');
      }
      periods = n;
    }
    else if (a == "--check") {
      offline_check = true;
    }
    else if (a.starts_with("--device=")) {
      device_name = a.substr(9);
    }
  }

  // --- Сцена: клипы генерируются процедурно (без внешних ассетов). ---
  S::AudioClip beep = MakeSine(48000, 440.0f, 14400, 0.5f);   // 0.3 с
  S::AudioClip drone = MakeSine(48000, 220.0f, 48000, 0.25f); // 1 с луп
  S::AudioClip track = MakeSine(48000, 330.0f, 48000, 0.35f); // 1 с музыка
  const String track_path = "/tmp/rg_sound_demo_track.wav";
  if (!WriteWav(track_path, track)) {
    rg_cout << "sound_demo: cannot write temp WAV\n";
    return 1;
  }

  S::AudioScene scene;
  scene.listener.position = K::vec3<float>(0, 0, 0);

  S::ReverbEffect master_reverb;
  master_reverb.room_size = 0.7f;
  master_reverb.wet = 0.15f;
  master_reverb.dry = 0.85f;
  scene.master.Add(&master_reverb);

  S::GameSound* bip = new S::GameSound(&beep);
  bip->name = "orbit-bip";
  bip->loop = true;
  bip->hrtf = true; // бинаурал вместо панорамы
  scene.Add(bip);

  S::Ambient* amb = new S::Ambient(&drone);
  amb->name = "drone-zone";
  amb->position = K::vec3<float>(4, 0, -4);
  amb->inner_radius = 3;
  amb->max_distance = 12;
  scene.Add(amb);
  amb->Play();

  S::Music* mus = new S::Music();
  mus->name = "bg-music";
  mus->fade_time = 0.5f;
  if (mus->Open(track_path)) {
    scene.Add(mus);
    mus->Play();
  }
  else {
    delete mus;
  }

  S::ProSound* pro = new S::ProSound();
  pro->name = "manual-sine";
  pro->Init(8192, 48000, 2);
  scene.Add(pro);
  pro->Play();

  // --- Устройство или offline. ---
  bool device_mode = false;
  if (!offline_check) {
    S::DeviceInitParams p;
    p.device_name = device_name;
    p.sample_rate = 48000;
    p.period_frames = 256;
    p.periods = 4;
    if (scene.InitDevice(S::DefaultApi(), p)) {
      device_mode = true;
    }
    else {
      rg_cout << "sound_demo: device unavailable, falling back to offline render\n";
      scene.Init(48000, 256);
    }
  }
  else {
    scene.Init(48000, 256);
  }

  const uint32_t period = 256;
  K::Array<float> buf;
  buf.resize(period * 2);
  float t = 0;
  double energy_l = 0, energy_r = 0;
  long rendered = 0;
  float feed[256 * 2];

  while (rendered < periods) {
    // Орбита бипа вокруг слушателя (радиус 5 м).
    bip->position = K::vec3<float>(5.0f * __builtin_cosf(t), 0,
                                   5.0f * __builtin_sinf(t));
    bip->velocity = K::vec3<float>(-5.0f * __builtin_sinf(t), 0,
                                    5.0f * __builtin_cosf(t));
    if (!bip->IsPlaying()) bip->Play();

    // ProSound: подаём 880 Гц порциями по периоду.
    for (uint32_t i = 0; i < period; ++i) {
      const float s = 0.2f * __builtin_sinf(2.0f * S::Pi * 880.0f *
        (t * 48000.0f + i) / 48000.0f);
      feed[i * 2] = s;
      feed[i * 2 + 1] = s;
    }
    pro->Push(feed, period);

    scene.Update(1.0f / 60.0f);
    if (!device_mode) {
      scene.Mix(buf.data(), period);
      energy_l += Rms(buf.data(), period, 0);
      energy_r += Rms(buf.data(), period, 1);
    }
    else {
      // Звук тянет поток устройства; ждём период.
      struct timespec ts = { 0, 5333333 }; // ~256/48000 с
      nanosleep(&ts, nullptr);
    }
    t += period / 48000.0f;
    ++rendered;
  }

  if (device_mode) {
    scene.ShutdownDevice();
    rg_cout << "sound_demo: " << to_string(rendered).c_str()
            << " period(s) rendered (" << S::ApiName(S::GetSoundDevice().CurrentApi())
            << ", device)\n";
  }
  else {
    const float avg_l = static_cast<float>(energy_l / rendered);
    const float avg_r = static_cast<float>(energy_r / rendered);
    rg_cout << "sound_demo: " << to_string(rendered).c_str()
            << " period(s) rendered (offline), avg RMS L="
            << to_string(avg_l).c_str() << " R=" << to_string(avg_r).c_str() << "\n";
    if (offline_check) {
      const bool ok = avg_l > 0.005f && avg_r > 0.005f && avg_l < 1.0f && avg_r < 1.0f;
      rg_cout << "sound_demo: --check " << (ok ? "OK" : "FAILED") << "\n";
      if (!ok) return 1;
    }
  }
  return 0;
}