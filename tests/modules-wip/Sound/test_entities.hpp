/**
 * @file
 * @brief Тесты иерархии сущностей и сцены: GameSound (one-shot/3D/Доплер),
 * Music (стриминг/fade/кроссфейд), Ambient (зона), ProSound (кольцо/
 * underrun/расписание), мастер-реверб, HRTF/окклюзия на сущности.
 *
 * Все проверки — offline-рендер (Mixer.Mix без устройства), детерминированы.
 */

RST_CASE(entities, gamesound_oneshot) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeConst(48000, 500, 1, 0.5f);
  GameSound* gs = new GameSound(&clip);
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  RST_CHECK(gs->IsPlaying());
  float out[256 * 2];
  scene.Update(0.016f);
  scene.Mix(out, 256);
  RST_CHECK(Tests::Rms(out, 256, 2, 0) > 0.1f);
  scene.Mix(out, 256); // клип закончился (500 кадров)
  scene.Update(0.016f);
  RST_CHECK(!gs->IsPlaying());
  scene.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.0f));
}

RST_CASE(entities, gamesound_spatial_left_right) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeSine(48000, 1000.0f, 4096, 1);
  GameSound* gs = new GameSound(&clip);
  gs->loop = true;
  gs->position = Kernel::vec3<float>(-10, 0, 0);
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  scene.Update(0.016f);
  float out[2048 * 2];
  scene.Mix(out, 2048);
  const float l = Tests::Rms(out, 2048, 2, 0);
  const float r = Tests::Rms(out, 2048, 2, 1);
  RST_CHECK(l > 0.03f);
  RST_CHECK(r < l * 0.05f);
  // Зеркально: источник справа.
  gs->position = Kernel::vec3<float>(10, 0, 0);
  scene.Update(0.016f);
  scene.Mix(out, 2048);
  const float l2 = Tests::Rms(out, 2048, 2, 0);
  const float r2 = Tests::Rms(out, 2048, 2, 1);
  RST_CHECK(r2 > 0.03f);
  RST_CHECK(l2 < r2 * 0.05f);
}

RST_CASE(entities, distance_attenuation) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeSine(48000, 1000.0f, 4096, 1);
  GameSound* gs = new GameSound(&clip);
  gs->loop = true;
  gs->position = Kernel::vec3<float>(0, 0, -1);
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  scene.Update(0.016f);
  float out[2048 * 2];
  scene.Mix(out, 2048);
  const float near_rms = Tests::Rms(out, 2048, 2, 0);
  gs->position = Kernel::vec3<float>(0, 0, -50);
  scene.Update(0.016f);
  scene.Mix(out, 2048);
  const float far_rms = Tests::Rms(out, 2048, 2, 0);
  RST_CHECK(near_rms > far_rms * 5.0f);
}

RST_CASE(entities, doppler_shift) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeSine(48000, 440.0f, 16384, 1);
  GameSound* gs = new GameSound(&clip);
  gs->loop = true;
  gs->position = Kernel::vec3<float>(0, 0, -5);
  gs->velocity = Kernel::vec3<float>(0, 0, 30); // летит к слушателю
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  scene.Update(0.016f);
  float out[4096 * 2];
  scene.Mix(out, 4096);
  // Доплер ~1.096: пик смещается с 440 Гц к ~482 Гц.
  const float g440 = Tests::Goertzel(out, 4096, 2, 0, 440, 48000);
  const float g482 = Tests::Goertzel(out, 4096, 2, 0, 482, 48000);
  RST_CHECK(g482 > g440 * 1.2f);
}

RST_CASE(entities, music_fade_in) {
  AudioScene scene;
  scene.Init(48000, 256);
  Music* mus = new Music();
  mus->fade_time = 0.2f;
  RST_REQUIRE(mus->Open(Kernel::String(Tests::OggAsset())));
  scene.Add(mus);
  RST_REQUIRE(mus->Play());
  scene.Update(0.0f);
  float out[256 * 2];
  scene.Mix(out, 256);
  RST_CHECK(Tests::Rms(out, 256, 2, 0) < 0.01f); // fade_gain = 0
  scene.Update(0.2f);
  scene.Mix(out, 256);
  RST_CHECK(Tests::Rms(out, 256, 2, 0) > 0.05f); // fade завершён
  RST_CHECK(mus->IsPlaying());
}

RST_CASE(entities, music_crossfade) {
  // Временный WAV-трек (1 кГц, 0.5 с).
  AudioClip tmp = Tests::MakeSine(48000, 1000.0f, 24000, 1);
  Kernel::Array<int16_t> s16;
  s16.resize(tmp.samples.size());
  FloatToS16(tmp.samples.data(), s16.data(), s16.size());
  auto bytes = Tests::MakeWav(1, 16, 1, 48000, Tests::S16Bytes(s16.data(), s16.size()));
  const Kernel::String wav_path = "/tmp/rg_sound_tests_track.wav";
  RST_REQUIRE(Tests::WriteTemp(wav_path, bytes));

  AudioScene scene;
  scene.Init(48000, 256);
  Music* mus = new Music();
  mus->fade_time = 0.1f;
  RST_REQUIRE(mus->Open(Kernel::String(Tests::OggAsset())));
  scene.Add(mus);
  RST_REQUIRE(mus->Play());
  scene.Update(0.1f); // fade-in завершён
  RST_CHECK(mus->track() == Kernel::String(Tests::OggAsset()));

  mus->SetTrack(wav_path, 0.1f);
  scene.Update(0.05f); // середина fade-out
  RST_CHECK(mus->IsPlaying());
  scene.Update(0.06f); // fade-out завершён → подмена трека
  RST_CHECK(mus->track() == wav_path);
  RST_CHECK(mus->IsPlaying());
  scene.Update(0.1f); // fade-in нового трека
  float out[256 * 2];
  scene.Mix(out, 256);
  RST_CHECK(Tests::Rms(out, 256, 2, 0) > 0.05f);
}

RST_CASE(entities, ambient_zone) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeConst(48000, 4096, 1, 0.5f);
  Ambient* amb = new Ambient(&clip);
  amb->inner_radius = 2;
  amb->max_distance = 10;
  amb->position = Kernel::vec3<float>(0, 0, -1); // внутри зоны
  scene.Add(amb);
  RST_REQUIRE(amb->Play());
  scene.Update(0.016f);
  float out[256 * 2];
  scene.Mix(out, 256);
  const float inside = Tests::Rms(out, 256, 2, 0);
  RST_CHECK(inside > 0.2f);
  amb->position = Kernel::vec3<float>(0, 0, -20); // вне зоны
  scene.Update(0.016f);
  scene.Mix(out, 256);
  const float outside = Tests::Rms(out, 256, 2, 0);
  RST_CHECK(outside < 0.01f);
}

RST_CASE(entities, prosound_push_play) {
  AudioScene scene;
  scene.Init(48000, 256);
  ProSound* pro = new ProSound();
  pro->Init(4096, 48000, 2);
  scene.Add(pro);
  float feed[1024 * 2];
  for (int i = 0; i < 1024 * 2; ++i) feed[i] = 0.4f;
  RST_CHECK(pro->Push(feed, 1024) == 1024);
  RST_CHECK(pro->Available() == 1024);
  RST_REQUIRE(pro->Play());
  float out[256 * 2];
  scene.Mix(out, 256);
  RST_CHECK(Near(out[10], 0.4f, 1e-3f));
  // Микшер читает с запасом на Catmull-Rom (258 кадров), carry возвращает 2.
  RST_CHECK(pro->Available() == 1024 - 258);
}

RST_CASE(entities, prosound_underrun) {
  AudioScene scene;
  scene.Init(48000, 256);
  ProSound* pro = new ProSound();
  pro->Init(4096, 48000, 2);
  scene.Add(pro);
  RST_REQUIRE(pro->Play());
  float out[256 * 2];
  scene.Mix(out, 256);
  RST_CHECK(Near(out[0], 0.0f));
  RST_CHECK(pro->Underruns() > 0);
  RST_CHECK(pro->IsPlaying()); // raw-голос не останавливается
}

RST_CASE(entities, prosound_start_delay) {
  AudioScene scene;
  scene.Init(48000, 256);
  ProSound* pro = new ProSound();
  pro->Init(4096, 48000, 2);
  pro->SetStartDelay(128);
  scene.Add(pro);
  float feed[512 * 2];
  for (int i = 0; i < 512 * 2; ++i) feed[i] = 0.4f;
  RST_REQUIRE(pro->Push(feed, 512) == 512);
  RST_REQUIRE(pro->Play());
  float out[256 * 2];
  scene.Mix(out, 256);
  bool silent_head = true;
  for (int i = 0; i < 128; ++i)
    if (out[i * 2] != 0.0f) silent_head = false;
  RST_CHECK(silent_head);
  RST_CHECK(Near(out[128 * 2], 0.4f, 1e-3f));
}

RST_CASE(entities, scene_master_reverb) {
  AudioScene scene;
  scene.Init(48000, 256);
  ReverbEffect rev;
  rev.room_size = 0.85f;
  rev.wet = 1.0f;
  rev.dry = 0.0f;
  scene.master.Add(&rev);
  AudioClip impulse = Tests::MakeConst(48000, 1, 1, 1.0f);
  GameSound* gs = new GameSound(&impulse);
  gs->spatial = false;
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  // Импульс + хвост реверба на мастер-шине (голос уже молчит).
  Kernel::Array<float> tail;
  tail.resize(48000 * 2);
  for (uint32_t block = 0; block < 48000 / 256; ++block)
    scene.Mix(tail.data() + block * 256 * 2, 256);
  RST_CHECK(!gs->IsPlaying());
  const float late = Tests::Rms(tail.data() + 3000 * 2, 4800, 2, 0);
  RST_CHECK(late > 1e-4f);
}

RST_CASE(entities, hrtf_entity) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeSine(48000, 3000.0f, 16384, 1);
  GameSound* gs = new GameSound(&clip);
  gs->loop = true;
  gs->hrtf = true;
  gs->position = Kernel::vec3<float>(10, 0, 0); // строго справа
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  scene.Update(0.016f);
  float out[4096 * 2];
  scene.Mix(out, 4096);
  const float l = Tests::Rms(out + 2048 * 2, 2048, 2, 0);
  const float r = Tests::Rms(out + 2048 * 2, 2048, 2, 1);
  RST_CHECK(r > l * 1.5f);
}

RST_CASE(entities, occlusion_entity) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeSine(48000, 10000.0f, 16384, 1);
  GameSound* gs = new GameSound(&clip);
  gs->loop = true;
  gs->spatial = false;
  scene.Add(gs);
  RST_REQUIRE(gs->Play());
  scene.Update(0.016f);
  float out[4096 * 2];
  scene.Mix(out, 4096);
  const float open = Tests::Rms(out + 2048 * 2, 2048, 2, 0);
  gs->occlusion = 1.0f; // за стеной
  scene.Update(0.016f);
  scene.Mix(out, 4096);
  const float occluded = Tests::Rms(out + 2048 * 2, 2048, 2, 0);
  RST_CHECK(open > 0.1f);
  RST_CHECK(occluded < open * 0.2f);
}

RST_CASE(entities, scene_remove_clear) {
  AudioScene scene;
  scene.Init(48000, 256);
  AudioClip clip = Tests::MakeConst(48000, 100, 1, 0.3f);
  GameSound* a = new GameSound(&clip);
  GameSound* b = new GameSound(&clip);
  scene.Add(a);
  scene.Add(b);
  RST_CHECK(scene.Count() == 2);
  RST_CHECK(scene.At(0) == a);
  scene.Remove(a);
  RST_CHECK(scene.Count() == 1);
  RST_CHECK(scene.At(0) == b);
  scene.Clear();
  RST_CHECK(scene.Count() == 0);
}