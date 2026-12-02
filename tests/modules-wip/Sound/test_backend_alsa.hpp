/**
 * @file
 * @brief Тесты бэкендов/диспетчера/устройства. ALSA-интеграция идёт через
 * null-устройство (headless, без звуковой карты); при отсутствии alsa-lib
 * интеграционные кейсы сообщают SKIP (DSP/микшер тестируются отдельно).
 */

#include <unistd.h>

namespace {

  /// Пробный pull: считает вызовы и проверяет заполнение.
  struct PullProbe {
    static inline volatile uint32_t calls = 0;
    static inline volatile int bad_frames = 0;
    static void Pull(float* out, uint32_t frames, void*) {
      for (uint32_t i = 0; i < frames * 2; ++i) out[i] = 0.25f;
      __atomic_add_fetch(&calls, 1, __ATOMIC_RELAXED);
    }
    static void Reset() {
      __atomic_store_n(&calls, 0, __ATOMIC_RELAXED);
      __atomic_store_n(&bad_frames, 0, __ATOMIC_RELAXED);
    }
    static uint32_t Calls() { return __atomic_load_n(&calls, __ATOMIC_RELAXED); }
  };

} // namespace

RST_CASE(backend, dispatch_tables) {
  RST_CHECK(Kernel::String(ApiName(Api::Alsa)) == "ALSA");
  RST_CHECK(Kernel::String(ApiName(Api::Wasapi)) == "WASAPI");
  RST_CHECK(Kernel::String(ApiName(Api::AAudio)) == "AAudio");
#if !defined(_WIN32) && !defined(__ANDROID__)
  RST_CHECK(DefaultApi() == Api::Alsa);
  RST_CHECK(!GetBackendApi(Api::Wasapi).Available());
  RST_CHECK(!GetBackendApi(Api::AAudio).Available());
  RST_CHECK(!Wasapi::Init(DeviceInitParams()));
  RST_CHECK(!AAudio::Init(DeviceInitParams()));
#endif
  RST_CHECK(GetBackendApi(Api::Alsa).Available() == Alsa::Available());
}

RST_CASE(backend, init_validation) {
  SoundDevice& dev = GetSoundDevice();
  DeviceInitParams p;
  p.device_name = "null";
  // Без pull — отказ в любом случае.
  RST_CHECK(!dev.Init(Api::Alsa, p));
  p.pull = &PullProbe::Pull;
  p.channels = 1; // микшер стерео — отказ
  RST_CHECK(!dev.Init(Api::Alsa, p));
  p.channels = 2;
  if (!Alsa::Available()) {
    // Заглушка: Init вежливо отказывает, устройство не открыто.
    RST_CHECK(!dev.Init(Api::Alsa, p));
    RST_CHECK(!dev.IsInit());
    rg_cout << "    (alsa-lib not available at build time: stub path)\n";
  }
}

RST_CASE(backend, null_device_play) {
  if (!Alsa::Available()) {
    rg_cout << "    SKIP: alsa-lib not available at build time\n";
    return;
  }
  PullProbe::Reset();
  SoundDevice& dev = GetSoundDevice();
  DeviceInitParams p;
  p.pull = &PullProbe::Pull;
  p.device_name = "null";
  p.sample_rate = 48000;
  p.period_frames = 256;
  p.periods = 4;
  RST_REQUIRE(dev.Init(Api::Alsa, p));
  RST_CHECK(dev.IsInit());
  RST_CHECK(dev.GetInfo().sample_rate == 48000);
  RST_CHECK(dev.GetInfo().period_frames == 256);
  RST_CHECK(dev.GetInfo().channels == 2);
  RST_REQUIRE(dev.Start());
  RST_CHECK(dev.IsRunning());
  usleep(100000); // 100 мс → десятки периодов
  dev.Stop();
  RST_CHECK(!dev.IsRunning());
  RST_CHECK(PullProbe::Calls() > 5);
  dev.Shutdown();
  RST_CHECK(!dev.IsInit());
}

RST_CASE(backend, device_lifecycle) {
  if (!Alsa::Available()) {
    rg_cout << "    SKIP: alsa-lib not available at build time\n";
    return;
  }
  PullProbe::Reset();
  SoundDevice& dev = GetSoundDevice();
  DeviceInitParams p;
  p.pull = &PullProbe::Pull;
  p.device_name = "null";
  RST_REQUIRE(dev.Init(Api::Alsa, p));
  RST_REQUIRE(dev.Start());
  usleep(30000);
  dev.Stop();
  RST_REQUIRE(dev.Start()); // повторный старт после остановки
  usleep(30000);
  RST_CHECK(PullProbe::Calls() > 2);
  dev.Shutdown();
}

RST_CASE(backend, switch_backend_runtime) {
  if (!Alsa::Available()) {
    rg_cout << "    SKIP: alsa-lib not available at build time\n";
    return;
  }
  SoundDevice& dev = GetSoundDevice();
  DeviceInitParams p;
  p.pull = &PullProbe::Pull;
  p.device_name = "null";
  RST_REQUIRE(dev.Init(Api::Alsa, p));
  RST_CHECK(dev.CurrentApi() == Api::Alsa);
  // WASAPI на Linux недоступен: переключение честно отказывает.
  RST_CHECK(!dev.SwitchBackend(Api::Wasapi, p));
  RST_CHECK(!dev.IsInit());
  // Возврат на ALSA работает.
  RST_REQUIRE(dev.Init(Api::Alsa, p));
  RST_CHECK(dev.IsInit());
  dev.Shutdown();
}

RST_CASE(backend, public_api_types) {
  // Публичные типы Sound: SoundEntity/AddEffect, Listener/Basis,
  // GameSound/SetClip, Music/Close, DSP-фильтры, Voice, DeviceInfo, Effect.
  SoundEntity e;
  GainEffect g(0.5f);
  e.AddEffect(&g);
  e.position = { 1, 2, 3 };
  Listener lis;
  ListenerBasis b = lis.Basis();
  RST_CHECK(b.forward.z == -1);
  AudioClip clip = Tests::MakeSine(48000, 440.0f, 256, 1);
  GameSound gs(&clip);
  gs.SetClip(&clip);
  Music mus;
  mus.Close();
  RST_CHECK(mus.track().empty()); // аксессор текущего трека
  const BackendApi& api = GetBackendApi(Api::Alsa);
  RST_CHECK(api.Init != nullptr);
  CombFilter comb;
  comb.Init(48000, 30.0f, 0.84f, 0.2f);
  const float cs = comb.ProcessSample(0.5f, 0);
  AllPassFilter ap;
  ap.Init(48000, 5.0f);
  const float as = ap.ProcessSample(cs);
  RST_CHECK(as == as); // конечное значение
  comb.Reset();
  ap.Reset();
  Voice v;
  RST_CHECK(!v.active);
  DeviceInfo info;
  info.name = "null";
  info.sample_rate = 48000;
  RST_CHECK(info.sample_rate == 48000);
  Effect* eff = &g;
  RST_CHECK(eff->enabled);
  FlacDecoder dec;
  dec.Close(); // без открытия — безопасно
  // AudioScene.InitDevice/ShutdownDevice через null-устройство.
  if (Alsa::Available()) {
    PullProbe::Reset();
    AudioScene scene;
    DeviceInitParams p;
    p.pull = &PullProbe::Pull;
    p.device_name = "null";
    p.sample_rate = 48000;
    p.period_frames = 256;
    p.periods = 4;
    RST_REQUIRE(scene.InitDevice(Api::Alsa, p));
    scene.ShutdownDevice();
  }
}