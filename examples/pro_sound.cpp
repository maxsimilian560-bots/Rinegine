/**
 * @file
 * @brief Пример Sound: профессиональная работа со звуком через ProSound —
 * ручная подача синтезированных буферов в SPSC-кольцо, sample-accurate
 * отложенный старт (SetStartDelay), счётчик нехватки данных (Underruns),
 * аддитивный синтез тембра, MIDI/SoundFont-рендер (Synth/MidiSequence,
 * ассеты генерируются в памяти — внешние файлы не нужны).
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

  // --- Минимальные MIDI/SF2-ассеты в памяти (как в тестах модуля) ---

  void Put16(K::Array<uint8_t>& v, uint16_t x) {
    v.push_back(static_cast<uint8_t>(x & 0xFF));
    v.push_back(static_cast<uint8_t>(x >> 8));
  }
  void Put32(K::Array<uint8_t>& v, uint32_t x) {
    for (int i = 0; i < 4; ++i) v.push_back(static_cast<uint8_t>((x >> (8 * i)) & 0xFF));
  }
  void PutBe16(K::Array<uint8_t>& v, uint16_t x) {
    v.push_back(static_cast<uint8_t>(x >> 8));
    v.push_back(static_cast<uint8_t>(x & 0xFF));
  }
  void PutBe32(K::Array<uint8_t>& v, uint32_t x) {
    for (int i = 3; i >= 0; --i) v.push_back(static_cast<uint8_t>((x >> (8 * i)) & 0xFF));
  }
  void PutTag(K::Array<uint8_t>& v, const char* t) {
    for (int i = 0; i < 4; ++i) v.push_back(static_cast<uint8_t>(t[i]));
  }
  void PutChunk(K::Array<uint8_t>& v, const char* t, const K::Array<uint8_t>& b) {
    PutTag(v, t);
    Put32(v, static_cast<uint32_t>(b.size()));
    for (size_t i = 0; i < b.size(); ++i) v.push_back(b[i]);
    if (b.size() & 1) v.push_back(0);
  }
  void PutName20(K::Array<uint8_t>& v, const char* n) {
    bool end = false;
    for (int i = 0; i < 20; ++i) {
      if (!end && n[i] == 0) end = true;
      v.push_back(end ? 0 : static_cast<uint8_t>(n[i]));
    }
  }
  void PutGen(K::Array<uint8_t>& v, uint16_t op, int16_t a) {
    Put16(v, op);
    Put16(v, static_cast<uint16_t>(a));
  }

  /// SF2: синус 440 Гц (0.1 с, луп), root 69, rate 48000, пресет 0/банк 0.
  K::Array<uint8_t> MakeSf2() {
    K::Array<uint8_t> smpl;
    for (uint32_t i = 0; i < 4800; ++i) {
      const float s = 0.8f * __builtin_sinf(2.0f * S::Pi * 440.0f * i / 48000.0f);
      Put16(smpl, static_cast<uint16_t>(static_cast<int16_t>(s * 32767.0f)));
    }
    K::Array<uint8_t> sdta;
    PutChunk(sdta, "smpl", smpl);

    K::Array<uint8_t> igen;
    PutGen(igen, 53, 0);   // sampleID 0
    PutGen(igen, 54, 1);   // loop
    PutGen(igen, 0, 0);
    K::Array<uint8_t> ibag;
    Put16(ibag, 0); Put16(ibag, 0);
    Put16(ibag, static_cast<uint16_t>(igen.size() / 4)); Put16(ibag, 0);
    K::Array<uint8_t> inst;
    PutName20(inst, "SineInst"); Put16(inst, 0);
    PutName20(inst, "EOI"); Put16(inst, 1);
    K::Array<uint8_t> imod;
    for (int i = 0; i < 10; ++i) imod.push_back(0);

    K::Array<uint8_t> pgen;
    PutGen(pgen, 41, 0);   // instrument 0
    PutGen(pgen, 0, 0);
    K::Array<uint8_t> pbag;
    Put16(pbag, 0); Put16(pbag, 0);
    Put16(pbag, static_cast<uint16_t>(pgen.size() / 4)); Put16(pbag, 0);
    K::Array<uint8_t> phdr;
    PutName20(phdr, "SinePreset");
    Put16(phdr, 0); Put16(phdr, 0); Put16(phdr, 0);
    Put32(phdr, 0); Put32(phdr, 0); Put32(phdr, 0);
    PutName20(phdr, "EOP");
    Put16(phdr, 0); Put16(phdr, 0); Put16(phdr, 1);
    Put32(phdr, 0); Put32(phdr, 0); Put32(phdr, 0);
    K::Array<uint8_t> pmod;
    for (int i = 0; i < 10; ++i) pmod.push_back(0);

    K::Array<uint8_t> shdr;
    PutName20(shdr, "Sine");
    Put32(shdr, 0); Put32(shdr, 4800);
    Put32(shdr, 0); Put32(shdr, 4800);
    Put32(shdr, 48000);
    shdr.push_back(69); shdr.push_back(0);
    Put16(shdr, 0); Put16(shdr, 1);
    PutName20(shdr, "EOS");
    for (int i = 0; i < 26; ++i) shdr.push_back(0);

    K::Array<uint8_t> pdta;
    PutChunk(pdta, "phdr", phdr);
    PutChunk(pdta, "pbag", pbag);
    PutChunk(pdta, "pmod", pmod);
    PutChunk(pdta, "pgen", pgen);
    PutChunk(pdta, "inst", inst);
    PutChunk(pdta, "ibag", ibag);
    PutChunk(pdta, "imod", imod);
    PutChunk(pdta, "igen", igen);
    PutChunk(pdta, "shdr", shdr);

    K::Array<uint8_t> v;
    PutTag(v, "RIFF");
    Put32(v, 0);
    PutTag(v, "sfbk");
    K::Array<uint8_t> lsdta;
    PutTag(lsdta, "sdta");
    for (size_t i = 0; i < sdta.size(); ++i) lsdta.push_back(sdta[i]);
    PutChunk(v, "LIST", lsdta);
    K::Array<uint8_t> lpdta;
    PutTag(lpdta, "pdta");
    for (size_t i = 0; i < pdta.size(); ++i) lpdta.push_back(pdta[i]);
    PutChunk(v, "LIST", lpdta);
    const uint32_t total = static_cast<uint32_t>(v.size() - 8);
    v[4] = static_cast<uint8_t>(total & 0xFF);
    v[5] = static_cast<uint8_t>((total >> 8) & 0xFF);
    v[6] = static_cast<uint8_t>((total >> 16) & 0xFF);
    v[7] = static_cast<uint8_t>((total >> 24) & 0xFF);
    return v;
  }

  /// SMF формат 0: 120 BPM, PPQ 480, нота 69 (0.5 с), end на 0.5 с.
  K::Array<uint8_t> MakeMidi() {
    K::Array<uint8_t> t;
    // delta 0 + tempo meta (500000 мкс = 0x07A120)
    t.push_back(0); t.push_back(0xFF); t.push_back(0x51); t.push_back(3);
    t.push_back(0x07); t.push_back(0xA1); t.push_back(0x20);
    // delta 0 + note on 69 vel 100
    t.push_back(0); t.push_back(0x90); t.push_back(69); t.push_back(100);
    // delta 480 (VLQ 0x83 0x60) + note off (running status, vel 0)
    t.push_back(0x83); t.push_back(0x60); t.push_back(69); t.push_back(0);
    // delta 0 + end of track
    t.push_back(0); t.push_back(0xFF); t.push_back(0x2F); t.push_back(0);
    K::Array<uint8_t> v;
    PutTag(v, "MThd");
    PutBe32(v, 6);
    PutBe16(v, 0); PutBe16(v, 1); PutBe16(v, 480);
    PutTag(v, "MTrk");
    PutBe32(v, static_cast<uint32_t>(t.size()));
    for (size_t i = 0; i < t.size(); ++i) v.push_back(t[i]);
    return v;
  }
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

    // 4. MIDI/SoundFont: секвенция рендерится блоками и подаётся в ProSound.
    S::SoundFont font;
    const K::Array<uint8_t> sf2 = MakeSf2();
    const bool font_ok = font.Parse(sf2.data(), sf2.size());
    S::MidiFile midi;
    const K::Array<uint8_t> mid = MakeMidi();
    const bool midi_ok = midi.Parse(mid.data(), mid.size());
    S::ProSound* ms = new S::ProSound();
    ms->Init(48000, 48000, 1);
    scene.Add(ms);
    ms->Play();
    S::MidiSequence seq;
    seq.Init(&font, &midi, 48000);
    K::Array<float> mbuf;
    mbuf.resize(256 * 2);
    K::Array<float> mono;
    mono.resize(256);
    float midi_energy = 0;
    uint32_t midi_blocks = 0;
    while (!seq.Done() && midi_blocks < 200) {
      for (size_t i = 0; i < mbuf.size(); ++i) mbuf[i] = 0;
      seq.Render(mbuf.data(), 256, 2);
      for (uint32_t i = 0; i < 256; ++i)
        mono[i] = (mbuf[i * 2] + mbuf[i * 2 + 1]) * 0.5f;
      ms->Push(mono.data(), 256);
      scene.Mix(buf.data(), 256);
      midi_energy += C::Rms(buf.data(), 256, 0);
      ++midi_blocks;
    }
    const bool seq_ok = font_ok && midi_ok && seq.Done() && midi_energy > 0.5f;
    rg_cout << "pro_sound: midi/sf2 blocks=" << to_string(midi_blocks).c_str()
            << " energy=" << to_string(midi_energy).c_str()
            << " " << (seq_ok ? "OK" : "FAIL") << "\n";
    ok = ok && seq_ok;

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