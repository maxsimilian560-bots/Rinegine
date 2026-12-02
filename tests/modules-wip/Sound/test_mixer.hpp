/**
 * @file
 * @brief Тесты микшера: голоса, ресемплинг, луп, стриминг, raw-кольцо,
 * мастер-громкость/ограничение, пул голосов, отложенный старт.
 */

namespace Rinegine::Sound::Tests {

  /// Синус-клип (interleaved float).
  inline AudioClip MakeSine(uint32_t rate, float freq, uint32_t frames,
                            uint32_t channels, float amp = 0.5f) {
    AudioClip c;
    c.sample_rate = rate;
    c.channels = channels;
    c.samples.resize(static_cast<size_t>(frames) * channels);
    for (uint32_t i = 0; i < frames; ++i) {
      const float s = amp * __builtin_sinf(2.0f * Pi * freq * i / rate);
      for (uint32_t ch = 0; ch < channels; ++ch)
        c.samples[i * channels + ch] = s;
    }
    return c;
  }

  /// Константный клип.
  inline AudioClip MakeConst(uint32_t rate, uint32_t frames, uint32_t channels,
                             float value) {
    AudioClip c;
    c.sample_rate = rate;
    c.channels = channels;
    c.samples.resize(static_cast<size_t>(frames) * channels);
    for (size_t i = 0; i < c.samples.size(); ++i) c.samples[i] = value;
    return c;
  }

} // namespace Rinegine::Sound::Tests

RST_CASE(mixer, silence) {
  Mixer m;
  m.Init(48000, 256);
  float out[256 * 2];
  for (int i = 0; i < 256 * 2; ++i) out[i] = 7.0f;
  m.Mix(out, 256);
  bool zero = true;
  for (int i = 0; i < 256 * 2; ++i) if (out[i] != 0.0f) zero = false;
  RST_CHECK(zero);
  RST_CHECK(m.ActiveCount() == 0);
}

RST_CASE(mixer, clip_unity_gain) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 1, 0.5f);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  float out[256 * 2];
  m.Mix(out, 256);
  bool ok = true;
  for (int i = 0; i < 256 * 2; ++i) if (!Near(out[i], 0.5f)) ok = false;
  RST_CHECK(ok);
  RST_CHECK(m.IsActive(v));
}

RST_CASE(mixer, clip_channel_gains) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 2, 0.8f);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  d.gain_l = 0.5f;
  d.gain_r = 0.25f;
  RST_REQUIRE(m.Play(d) >= 0);
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.4f, 1e-3f));
  RST_CHECK(Near(out[1], 0.2f, 1e-3f));
}

RST_CASE(mixer, resample_length) {
  Mixer m;
  m.Init(48000, 256);
  // 100 кадров @24000 → rate 0.5 → ~200 кадров на устройстве 48000.
  AudioClip c = Tests::MakeConst(24000, 100, 1, 0.6f);
  VoiceDesc d;
  d.clip = &c;
  d.rate = 24000.0 / 48000.0; // частота источника / частота устройства
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  float out[512 * 2];
  m.Mix(out, 512);
  uint32_t nonzero = 0;
  for (int i = 0; i < 512; ++i)
    if (out[i * 2] > 0.1f) ++nonzero;
  RST_CHECK(nonzero >= 195 && nonzero <= 205);
  RST_CHECK(!m.IsActive(v)); // не-loop клип закончился
}

RST_CASE(mixer, resample_sine_pitch) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeSine(48000, 440.0f, 8192, 1);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  d.rate = 2.0; // октава вверх
  RST_REQUIRE(m.Play(d) >= 0);
  float out[4096 * 2];
  m.Mix(out, 4096);
  const float g440 = Tests::Goertzel(out, 4096, 2, 0, 440, 48000);
  const float g880 = Tests::Goertzel(out, 4096, 2, 0, 880, 48000);
  RST_CHECK(g880 > g440 * 2.0f);
  RST_CHECK(g880 > 0.1f);
}

RST_CASE(mixer, loop_wrap) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeSine(48000, 1000.0f, 100, 1);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  float out[256 * 2];
  bool continuous = true;
  for (int block = 0; block < 20; ++block) {
    m.Mix(out, 256);
    if (Tests::Rms(out, 256, 2, 0) < 0.1f) continuous = false;
  }
  RST_CHECK(continuous);
  RST_CHECK(m.IsActive(v));
}

RST_CASE(mixer, stop_and_pool) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 1, 0.3f);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  m.Stop(v);
  RST_CHECK(!m.IsActive(v));
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.0f));
  // Пул: 64 голоса занимаются, 65-й отклоняется.
  int ids[64];
  for (int i = 0; i < 64; ++i) {
    ids[i] = m.Play(d);
    RST_REQUIRE(ids[i] >= 0);
  }
  RST_CHECK(m.Play(d) == -1);
  RST_CHECK(m.ActiveCount() == 64);
  m.StopAll();
  RST_CHECK(m.ActiveCount() == 0);
}

RST_CASE(mixer, multivoice_sum_limit) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip a = Tests::MakeConst(48000, 1000, 1, 0.2f);
  AudioClip b = Tests::MakeConst(48000, 1000, 1, 0.3f);
  VoiceDesc d;
  d.loop = true;
  d.clip = &a;
  RST_REQUIRE(m.Play(d) >= 0);
  d.clip = &b;
  RST_REQUIRE(m.Play(d) >= 0);
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.5f, 1e-3f));
  // Сумма > 1 ограничивается.
  AudioClip hot = Tests::MakeConst(48000, 1000, 1, 0.8f);
  d.clip = &hot;
  RST_REQUIRE(m.Play(d) >= 0);
  RST_REQUIRE(m.Play(d) >= 0);
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 1.0f, 1e-3f));
}

RST_CASE(mixer, stream_wav_matches_clip) {
  Kernel::Array<int16_t> ramp;
  ramp.resize(128);
  for (int i = 0; i < 128; ++i)
    ramp[i] = static_cast<int16_t>(__builtin_sinf(2.0f * Pi * i / 128.0f) * 16000);
  auto bytes = Tests::MakeWav(1, 16, 1, 48000,
    Tests::S16Bytes(ramp.data(), 128));
  const Kernel::String path = "/tmp/rg_sound_tests_mixer.wav";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  WavDecoder dec;
  RST_REQUIRE(dec.Open(path));
  Mixer m;
  m.Init(48000, 256);
  VoiceDesc d;
  d.stream = &dec;
  d.loop = true;
  RST_REQUIRE(m.Play(d) >= 0);
  float out[256 * 2];
  m.Mix(out, 256);
  // Сравниваем с эталонным клипом (тот же WAV, загруженный целиком).
  AudioClip clip;
  RST_REQUIRE(LoadWav(path, clip));
  VoiceDesc d2;
  d2.clip = &clip;
  d2.loop = true;
  Mixer m2;
  m2.Init(48000, 256);
  RST_REQUIRE(m2.Play(d2) >= 0);
  float ref[256 * 2];
  m2.Mix(ref, 256);
  float max_diff = 0;
  for (int i = 0; i < 256 * 2; ++i) {
    const float diff = out[i] - ref[i];
    const float ad = diff < 0 ? -diff : diff;
    if (ad > max_diff) max_diff = ad;
  }
  RST_CHECK(max_diff < 0.02f);
}

RST_CASE(mixer, stream_loop_continuous) {
  Kernel::Array<int16_t> ramp;
  ramp.resize(128);
  for (int i = 0; i < 128; ++i)
    ramp[i] = static_cast<int16_t>(__builtin_sinf(2.0f * Pi * i / 128.0f) * 16000);
  auto bytes = Tests::MakeWav(1, 16, 1, 48000,
    Tests::S16Bytes(ramp.data(), 128));
  RST_REQUIRE(Tests::WriteTemp("/tmp/rg_sound_tests_mixer.wav", bytes));
  WavDecoder dec;
  RST_REQUIRE(dec.Open(Kernel::String("/tmp/rg_sound_tests_mixer.wav")));
  Mixer m;
  m.Init(48000, 256);
  VoiceDesc d;
  d.stream = &dec;
  d.loop = true;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  float out[256 * 2];
  bool continuous = true;
  for (int block = 0; block < 10; ++block) {
    m.Mix(out, 256);
    if (Tests::Rms(out, 256, 2, 0) < 0.05f) continuous = false;
  }
  RST_CHECK(continuous);
  RST_CHECK(m.IsActive(v));
}

RST_CASE(mixer, raw_ring_and_underrun) {
  Mixer m;
  m.Init(48000, 256);
  RingBuffer ring;
  ring.Init(4096);
  VoiceDesc d;
  d.raw = &ring;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  float out[256 * 2];
  // Пустое кольцо → тишина + underrun.
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.0f));
  RST_CHECK(m.Underruns(v) > 0);
  // Подаём константу → звук появляется.
  float feed[512 * 2];
  for (int i = 0; i < 512 * 2; ++i) feed[i] = 0.4f;
  RST_CHECK(ring.Push(feed, 512 * 2) == 512 * 2);
  m.Mix(out, 256);
  RST_CHECK(Near(out[10], 0.4f, 1e-3f));
  RST_CHECK(m.IsActive(v)); // raw не останавливается по нехватке
}

RST_CASE(mixer, start_delay) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 1, 0.7f);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  d.start_delay = 100;
  RST_REQUIRE(m.Play(d) >= 0);
  float out[256 * 2];
  m.Mix(out, 256);
  bool silent_head = true;
  for (int i = 0; i < 100; ++i)
    if (out[i * 2] != 0.0f) silent_head = false;
  RST_CHECK(silent_head);
  RST_CHECK(Near(out[100 * 2], 0.7f, 1e-3f));
  RST_CHECK(Near(out[255 * 2], 0.7f, 1e-3f));
}

RST_CASE(mixer, mono_upmix) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeSine(48000, 1000.0f, 1024, 1);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  RST_REQUIRE(m.Play(d) >= 0);
  float out[256 * 2];
  m.Mix(out, 256);
  bool equal = true;
  for (int i = 0; i < 256; ++i)
    if (!Near(out[i * 2], out[i * 2 + 1])) equal = false;
  RST_CHECK(equal);
  RST_CHECK(Tests::Rms(out, 256, 2, 0) > 0.1f);
}

RST_CASE(mixer, master_gain) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 1, 0.5f);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  RST_REQUIRE(m.Play(d) >= 0);
  m.SetMasterGain(0.5f);
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.25f, 1e-3f));
}

RST_CASE(mixer, info_getters) {
  Mixer m;
  m.Init(44100, 128);
  RST_CHECK(m.SampleRate() == 44100);
  RST_CHECK(m.PeriodFrames() == 128);
  m.Init(0, 0); // нули → значения по умолчанию
  RST_CHECK(m.SampleRate() == 48000);
  RST_CHECK(m.PeriodFrames() == 256);
}

RST_CASE(mixer, setters_after_play) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 2, 0.8f);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  m.SetGain(v, 0.5f, 0.25f);
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.4f, 1e-3f));
  RST_CHECK(Near(out[1], 0.2f, 1e-3f));
  m.SetLoop(v, false);
  m.SetRate(v, 1.0);
  // не-loop клип конечен: после проигрывания голос деактивируется
  for (int i = 0; i < 10; ++i) m.Mix(out, 256);
  RST_CHECK(!m.IsActive(v));
  // сеттеры с неверным id игнорируются (не падают)
  m.SetGain(-1, 1, 1);
  m.SetRate(999, 2.0);
  m.SetLoop(-5, true);
  RST_CHECK(m.ActiveCount() == 0);
}

RST_CASE(mixer, voice_effect_chain) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 1, 0.8f);
  GainEffect g(0.5f);
  EffectChain chain;
  chain.Add(&g);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  const int v = m.Play(d);
  RST_REQUIRE(v >= 0);
  m.SetEffects(v, &chain);
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.4f, 1e-3f)); // 0.8 * 0.5
}

RST_CASE(mixer, master_chain) {
  Mixer m;
  m.Init(48000, 256);
  AudioClip c = Tests::MakeConst(48000, 1000, 1, 0.8f);
  GainEffect g(0.5f);
  EffectChain master;
  master.Add(&g);
  VoiceDesc d;
  d.clip = &c;
  d.loop = true;
  RST_REQUIRE(m.Play(d) >= 0);
  m.SetMasterChain(&master);
  float out[256 * 2];
  m.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.4f, 1e-3f));
}

RST_CASE(mixer, detail_cubic) {
  // Cubic проходит через y1 при frac=0 и через y2 при frac→1
  RST_CHECK(Near(detail::Cubic(0, 1, 2, 3, 0.0f), 1.0f, 1e-4f));
  RST_CHECK(Near(detail::Cubic(0, 1, 2, 3, 1.0f), 2.0f, 1e-4f));
  // линейный сигнал воспроизводится точно
  RST_CHECK(Near(detail::Cubic(0, 1, 2, 3, 0.5f), 1.5f, 1e-4f));
}

RST_CASE(mixer, detail_sample_at) {
  const float buf[6] = { 10, 20, 30, 40, 50, 60 }; // 3 кадра, 2 канала
  RST_CHECK(Near(detail::SampleAt(buf, 2, 3, 1, 0, false), 30.0f));
  RST_CHECK(Near(detail::SampleAt(buf, 2, 3, 1, 1, false), 40.0f));
  // clamp: idx за пределами → крайний
  RST_CHECK(Near(detail::SampleAt(buf, 2, 3, -5, 0, false), 10.0f));
  RST_CHECK(Near(detail::SampleAt(buf, 2, 3, 99, 0, false), 50.0f));
  // loop: заворот по модулю кадров
  RST_CHECK(Near(detail::SampleAt(buf, 2, 3, 4, 0, true), 30.0f)); // 4%3=1
  RST_CHECK(Near(detail::SampleAt(buf, 2, 3, -1, 0, true), 50.0f)); // -1→2
  RST_CHECK(Near(detail::SampleAt(buf, 2, 0, 0, 0, false), 0.0f)); // 0 кадров
}

RST_CASE(mixer, ring_available_clear) {
  RingBuffer ring;
  ring.Init(8);
  RST_CHECK(ring.Available() == 0);
  const float src[4] = { 1, 2, 3, 4 };
  RST_CHECK(ring.Push(src, 4) == 4);
  RST_CHECK(ring.Available() == 4);
  float dst[4] = { 0, 0, 0, 0 };
  RST_CHECK(ring.Pop(dst, 4) == 4);
  RST_CHECK(Near(dst[0], 1.0f) && Near(dst[3], 4.0f));
  RST_CHECK(ring.Available() == 0);
  ring.Push(src, 4);
  ring.Clear();
  RST_CHECK(ring.Available() == 0);
}