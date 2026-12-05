#pragma once
/**
 * @file
 * @brief Тесты MIDI/SoundFont-синтезатора: тон/высота, ADSR-release,
 * one-shot/лупы, voice stealing, sustain-педаль, pitch bend, program change,
 * MidiSequence и живая подача через ProSound.
 */

RST_CASE(synth, note_on_renders_tone) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127); // root 69 → 440 Гц
  RST_CHECK(s.ActiveVoices() == 1);
  Kernel::Array<float> buf;
  buf.resize(4800 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 4800, 2);
  const float rms = Tests::Rms(buf.data() + 1200 * 2, 3600, 2, 0);
  RST_CHECK(rms > 0.2f);
  const float e440 = Tests::Goertzel(buf.data(), 4800, 2, 0, 440.0f, 48000.0f);
  const float e880 = Tests::Goertzel(buf.data(), 4800, 2, 0, 880.0f, 48000.0f);
  RST_CHECK(e440 > e880 * 4.0f);
}

RST_CASE(synth, pitch_transposition) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 81, 127); // +12 полутонов → 880 Гц
  Kernel::Array<float> buf;
  buf.resize(9600 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 9600, 2);
  const float e440 = Tests::Goertzel(buf.data(), 9600, 2, 0, 440.0f, 48000.0f);
  const float e880 = Tests::Goertzel(buf.data(), 9600, 2, 0, 880.0f, 48000.0f);
  RST_CHECK(e880 > e440 * 4.0f);
}

RST_CASE(synth, note_off_releases) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127);
  Kernel::Array<float> buf;
  buf.resize(48000 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 2400, 2);
  s.NoteOff(0, 69);
  s.Render(buf.data(), 48000, 2);
  RST_CHECK(s.ActiveVoices() == 0);
  // Хвост после release — тишина.
  const float tail = Tests::Rms(buf.data() + 24000 * 2, 24000, 2, 0);
  RST_CHECK(Near(tail, 0.0f, 1e-4f));
}

RST_CASE(synth, one_shot_ends) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(); // 0.1 с, no loop
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127);
  Kernel::Array<float> buf;
  buf.resize(9600 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 9600, 2); // 0.2 с > длины сэмпла
  RST_CHECK(s.ActiveVoices() == 0);
}

RST_CASE(synth, loop_sustains) {
  Tests::Sf2Opts o;
  o.loop = true;
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127);
  Kernel::Array<float> buf;
  buf.resize(24000 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 24000, 2); // 0.5 с — сэмпл лупится
  RST_CHECK(s.ActiveVoices() == 1);
  const float rms = Tests::Rms(buf.data() + 12000 * 2, 12000, 2, 0);
  RST_CHECK(rms > 0.2f);
}

RST_CASE(synth, voice_stealing) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  for (uint8_t k = 40; k < 80; ++k) s.NoteOn(0, k, 100);
  RST_CHECK(s.ActiveVoices() <= Synth::MaxVoices);
  RST_CHECK(s.ActiveVoices() == Synth::MaxVoices);
  s.AllNotesOff();
  RST_CHECK(s.ActiveVoices() == 0);
}

RST_CASE(synth, sustain_pedal) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.ControlChange(0, 64, 127);
  s.NoteOn(0, 69, 127);
  s.NoteOff(0, 69);
  RST_CHECK(s.ActiveVoices() == 1); // педаль держит
  Kernel::Array<float> buf;
  buf.resize(48000 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 2400, 2);
  s.ControlChange(0, 64, 0);
  s.Render(buf.data(), 48000, 2);
  RST_CHECK(s.ActiveVoices() == 0);
}

RST_CASE(synth, pitch_bend) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127);
  s.PitchBend(0, 127, 127); // +2 полутона → ~493.9 Гц
  Kernel::Array<float> buf;
  buf.resize(9600 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 9600, 2);
  const float e440 = Tests::Goertzel(buf.data(), 9600, 2, 0, 440.0f, 48000.0f);
  const float e494 = Tests::Goertzel(buf.data(), 9600, 2, 0, 493.88f, 48000.0f);
  RST_CHECK(e494 > e440 * 2.0f);
}

RST_CASE(synth, program_change_selects_preset) {
  Tests::Sf2Opts o;
  o.program = 3;
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127); // program 0 — пресета нет
  RST_CHECK(s.ActiveVoices() == 0);
  s.ProgramChange(0, 3);
  s.NoteOn(0, 69, 127);
  RST_CHECK(s.ActiveVoices() == 1);
}

RST_CASE(synth, midi_sequence_playback) {
  Tests::Sf2Opts o;
  o.loop = true;    // нота держится до note off (0.5 с при 120 BPM)
  o.program = 5;    // BasicTrack шлёт program change 5
  Kernel::Array<uint8_t> sf2 = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(sf2.data(), sf2.size()));
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(Tests::BasicTrack()); // нота 60, on 0 с / off 0.5 с
  Kernel::Array<uint8_t> mid = Tests::BuildSmf(0, 480, tracks);
  MidiFile file;
  RST_REQUIRE(file.Parse(mid.data(), mid.size()));
  MidiSequence seq;
  seq.Init(&font, &file, 48000.0f);
  Kernel::Array<float> buf;
  buf.resize(4800 * 2);
  float energy = 0;
  uint32_t blocks = 0;
  while (!seq.Done() && blocks < 300) {
    for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
    seq.Render(buf.data(), 4800, 2);
    energy += Tests::Rms(buf.data(), 4800, 2, 0);
    ++blocks;
  }
  RST_CHECK(seq.Done());
  RST_CHECK(blocks >= 5 && blocks <= 12); // ~0.5 с ноты + release
  RST_CHECK(energy > 1.0f); // нота звучала
  seq.Restart();
  RST_CHECK(seq.Position() == 0.0);
}

RST_CASE(synth, prosound_live_feed) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  Synth s;
  s.Init(&font, 48000.0f);
  s.NoteOn(0, 69, 127);
  ProSound ps;
  ps.Init(48000, 48000, 2);
  Kernel::Array<float> buf;
  buf.resize(4800 * 2);
  for (size_t i = 0; i < buf.size(); ++i) buf[i] = 0;
  s.Render(buf.data(), 4800, 2);
  RST_CHECK(ps.Push(buf.data(), 4800) == 4800);
  RST_CHECK(ps.Available() == 4800);
}