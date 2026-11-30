/**
 * @file
 * @brief Пример Sound: стриминговая музыка с кроссфейдом. Music грузит
 * WAV-треки через OpenDecoder (порционное декодирование в потоке микшера),
 * fade-in при старте и плавная смена трека SetTrack(path, sec).
 *
 * Сборка (из корня фреймворка):
 *   echo "$PWD/linux-wkernel.rgset" | ./bin/rgcmd
 *   echo "$PWD/linux-wsound.rgset" | ./bin/rgcmd
 *   echo "$PWD/music_player.rgset" | ./bin/rgcmd
 * Запуск: ./music_player [--periods=N] [--device=NAME] [--check]
 *   --check: offline-рендер, проверка fade-in и смены трека (устройство не
 *   нужно); --device=null — headless через ALSA null-плагин.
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

  // Два процедурных трека (разные тональности), стерео WAV.
  const S::AudioClip track_a = C::MakeSine(48000, 330.0f, 48000, 0.35f, 2);
  const S::AudioClip track_b = C::MakeSine(48000, 440.0f, 48000, 0.35f, 2);
  const String path_a = "/tmp/rg_music_player_a.wav";
  const String path_b = "/tmp/rg_music_player_b.wav";
  if (!C::WriteWav(path_a, track_a) || !C::WriteWav(path_b, track_b)) {
    rg_cout << "music_player: cannot write temp WAVs\n";
    return 1;
  }

  S::AudioScene scene;
  S::Music* mus = new S::Music();
  mus->name = "stream-music";
  mus->fade_time = 0.2f;
  if (!mus->Open(path_a)) {
    rg_cout << "music_player: cannot open track A\n";
    delete mus;
    return 1;
  }
  scene.Add(mus);
  mus->Play();

  bool device_mode = false;
  if (!args.check) {
    S::DeviceInitParams p;
    p.device_name = args.device;
    p.sample_rate = 48000;
    p.period_frames = 256;
    p.periods = 4;
    if (scene.InitDevice(S::DefaultApi(), p)) device_mode = true;
    else {
      rg_cout << "music_player: device unavailable, falling back to offline\n";
      scene.Init(48000, 256);
    }
  }
  else {
    scene.Init(48000, 256);
  }

  const uint32_t period = 256;
  const float dt = period / 48000.0f;
  K::Array<float> buf;
  buf.resize(period * 2);

  bool switched = false;
  double energy = 0;
  long rendered = 0;
  // Момент кроссфейда: примерно на 40% пути.
  const long switch_at = args.periods * 2 / 5;

  while (rendered < args.periods) {
    if (!switched && rendered >= switch_at) {
      mus->SetTrack(path_b, 0.2f); // плавная смена A → B
      switched = true;
    }
    scene.Update(dt);
    if (!device_mode) {
      scene.Mix(buf.data(), period);
      energy += C::Rms(buf.data(), period, 0);
    }
    else {
      C::WaitPeriod(period, 48000);
    }
    ++rendered;
  }

  const bool track_is_b = mus->track() == path_b;
  if (device_mode) {
    scene.ShutdownDevice();
    rg_cout << "music_player: " << to_string(rendered).c_str()
            << " period(s) rendered (" << S::ApiName(S::GetSoundDevice().CurrentApi())
            << ", device), track=" << (track_is_b ? "B" : "A") << "\n";
  }
  else {
    const float avg = static_cast<float>(energy / rendered);
    rg_cout << "music_player: " << to_string(rendered).c_str()
            << " period(s) rendered (offline), avg RMS=" << to_string(avg).c_str()
            << ", crossfade=" << (switched ? "yes" : "no")
            << ", track=" << (track_is_b ? "B" : "A") << "\n";
    if (args.check) {
      const bool ok = avg > 0.01f && avg < 1.0f && switched && track_is_b;
      rg_cout << "music_player: --check " << (ok ? "OK" : "FAILED") << "\n";
      if (!ok) return 1;
    }
  }
  return 0;
}