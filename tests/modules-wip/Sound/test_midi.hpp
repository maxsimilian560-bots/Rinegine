#pragma once
/**
 * @file
 * @brief Тесты SMF-парсера: формат 0/1, running status, tempo map,
 * SMPTE division, VLQ, устойчивость к повреждённым данным.
 */

namespace Rinegine::Sound::Tests {

  /// VLQ (big-endian 7-бит группы) для delta-time.
  inline void PutVlq(Kernel::Array<uint8_t>& v, uint32_t x) {
    uint8_t tmp[4];
    int n = 0;
    tmp[n++] = static_cast<uint8_t>(x & 0x7F);
    x >>= 7;
    while (x > 0) { tmp[n++] = static_cast<uint8_t>((x & 0x7F) | 0x80); x >>= 7; }
    while (n > 0) v.push_back(tmp[--n]);
  }

  /// Сборка SMF: MThd + треки (тела — последовательности delta+событие).
  inline Kernel::Array<uint8_t> BuildSmf(uint16_t format, int16_t division,
      const Kernel::Array<Kernel::Array<uint8_t>>& tracks) {
    Kernel::Array<uint8_t> v;
    PutTag(v, "MThd");
    PutBeU32(v, 6);
    PutBeU16(v, format);
    PutBeU16(v, static_cast<uint16_t>(tracks.size()));
    PutBeU16(v, static_cast<uint16_t>(division));
    for (size_t i = 0; i < tracks.size(); ++i) {
      PutTag(v, "MTrk");
      PutBeU32(v, static_cast<uint32_t>(tracks[i].size()));
      for (size_t k = 0; k < tracks[i].size(); ++k) v.push_back(tracks[i][k]);
    }
    return v;
  }

  /// Трек формата 0: tempo 120 BPM, program 5, note on/off (running status),
  /// CC sustain, pitch bend, end. Длительность ноты — 480 тиков (0.5 с).
  inline Kernel::Array<uint8_t> BasicTrack() {
    Kernel::Array<uint8_t> t;
    PutVlq(t, 0); t.push_back(0xFF); t.push_back(0x51); PutVlq(t, 3);
    t.push_back(0x07); t.push_back(0xA1); t.push_back(0x20); // 500000 мкс
    PutVlq(t, 0); t.push_back(0xC0); t.push_back(5);
    PutVlq(t, 0); t.push_back(0x90); t.push_back(60); t.push_back(100);
    PutVlq(t, 480); t.push_back(60); t.push_back(0); // running status, vel 0
    PutVlq(t, 0); t.push_back(0xB0); t.push_back(64); t.push_back(127);
    PutVlq(t, 0); t.push_back(0xE0); t.push_back(0); t.push_back(64);
    PutVlq(t, 480); t.push_back(0xFF); t.push_back(0x2F); PutVlq(t, 0);
    return t;
  }

} // namespace Rinegine::Sound::Tests

RST_CASE(midi, parse_format0) {
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(Tests::BasicTrack());
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, 480, tracks);
  MidiFile m;
  RST_REQUIRE(m.Parse(bytes.data(), bytes.size()));
  RST_CHECK(m.format == 0);
  RST_CHECK(m.tracks == 1);
  RST_CHECK(m.division == 480);
  // tempo + program + noteon + noteoff(running) + cc + bend = 6 событий
  RST_CHECK(m.events.size() == 6);
  RST_CHECK(m.events[0].status == 0xFF && m.events[0].meta_type == 0x51);
  RST_CHECK(m.events[0].tempo_us == 500000);
  RST_CHECK(m.events[1].status == 0xC0 && m.events[1].data1 == 5);
  RST_CHECK(m.events[2].status == 0x90 && m.events[2].data1 == 60
            && m.events[2].data2 == 100);
  RST_CHECK(m.events[3].status == 0x90 && m.events[3].data2 == 0); // running
  RST_CHECK(m.events[4].status == 0xB0 && m.events[4].data1 == 64);
  RST_CHECK(m.events[5].status == 0xE0 && m.events[5].data2 == 64);
}

RST_CASE(midi, tempo_map_seconds) {
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(Tests::BasicTrack());
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, 480, tracks);
  MidiFile m;
  RST_REQUIRE(m.Parse(bytes.data(), bytes.size()));
  // 120 BPM, PPQ 480: 480 тиков = 0.5 с; note off на 960 = 1.0 с.
  RST_CHECK(m.events[2].tick == 0);
  RST_CHECK(m.events[3].tick == 480);
  RST_CHECK(Near(static_cast<float>(m.events[3].seconds), 0.5f, 1e-5f));
  RST_CHECK(Near(static_cast<float>(m.duration), 1.0f, 1e-5f));
  RST_CHECK(Near(static_cast<float>(m.TicksToSeconds(960)), 1.0f, 1e-5f));
  RST_CHECK(Near(static_cast<float>(m.TicksToSeconds(240)), 0.25f, 1e-5f));
}

RST_CASE(midi, tempo_change) {
  Kernel::Array<uint8_t> t;
  PutVlq(t, 0); t.push_back(0xFF); t.push_back(0x51); PutVlq(t, 3);
  t.push_back(0x07); t.push_back(0xA1); t.push_back(0x20); // 500000
  PutVlq(t, 480); t.push_back(0xFF); t.push_back(0x51); PutVlq(t, 3);
  t.push_back(0x03); t.push_back(0xD0); t.push_back(0x90); // 250000
  PutVlq(t, 480); t.push_back(0x90); t.push_back(60); t.push_back(100);
  PutVlq(t, 0); t.push_back(0xFF); t.push_back(0x2F); PutVlq(t, 0);
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(t);
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, 480, tracks);
  MidiFile m;
  RST_REQUIRE(m.Parse(bytes.data(), bytes.size()));
  // tick 960: 0.5 с (120 BPM) + 0.25 с (240 BPM) = 0.75 с.
  const MidiEvent& note = m.events[m.events.size() - 1];
  RST_CHECK(note.status == 0x90);
  RST_CHECK(note.tick == 960);
  RST_CHECK(Near(static_cast<float>(note.seconds), 0.75f, 1e-5f));
}

RST_CASE(midi, format1_merged_tracks) {
  Kernel::Array<uint8_t> t0;
  PutVlq(t0, 0); t0.push_back(0xFF); t0.push_back(0x51); PutVlq(t0, 3);
  t0.push_back(0x07); t0.push_back(0xA1); t0.push_back(0x20);
  PutVlq(t0, 0); t0.push_back(0xFF); t0.push_back(0x2F); PutVlq(t0, 0);
  Kernel::Array<uint8_t> t1;
  PutVlq(t1, 240); t1.push_back(0x90); t1.push_back(64); t1.push_back(90);
  PutVlq(t1, 240); t1.push_back(0x80); t1.push_back(64); t1.push_back(0);
  PutVlq(t1, 0); t1.push_back(0xFF); t1.push_back(0x2F); PutVlq(t1, 0);
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(t0);
  tracks.push_back(t1);
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(1, 480, tracks);
  MidiFile m;
  RST_REQUIRE(m.Parse(bytes.data(), bytes.size()));
  RST_CHECK(m.format == 1);
  RST_CHECK(m.events.size() == 3); // tempo + on + off
  RST_CHECK(m.events[1].tick == 240 && m.events[1].status == 0x90);
  RST_CHECK(m.events[2].tick == 480 && m.events[2].status == 0x80);
  RST_CHECK(Near(static_cast<float>(m.events[1].seconds), 0.25f, 1e-5f));
}

RST_CASE(midi, smpte_division) {
  // SMPTE 25 кадров/с × 40 тиков = 1000 тиков/с: hi-байт = -25 (0xE7),
  // lo-байт = 40 (0x28) → division = 0xE728 = -6360.
  Kernel::Array<uint8_t> t;
  PutVlq(t, 1000); t.push_back(0x90); t.push_back(60); t.push_back(100);
  PutVlq(t, 0); t.push_back(0xFF); t.push_back(0x2F); PutVlq(t, 0);
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(t);
  const int16_t smpte = static_cast<int16_t>((-25 << 8) | 40);
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, smpte, tracks);
  MidiFile m;
  RST_REQUIRE(m.Parse(bytes.data(), bytes.size()));
  RST_CHECK(m.events.size() == 1);
  RST_CHECK(Near(static_cast<float>(m.events[0].seconds), 1.0f, 1e-5f));
}

RST_CASE(midi, vlq_multibyte) {
  // delta 0x3FFF (16383) — двухбайтовый VLQ; нота на тике 16383.
  Kernel::Array<uint8_t> t;
  PutVlq(t, 16383); t.push_back(0x90); t.push_back(60); t.push_back(100);
  PutVlq(t, 0); t.push_back(0xFF); t.push_back(0x2F); PutVlq(t, 0);
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(t);
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, 480, tracks);
  MidiFile m;
  RST_REQUIRE(m.Parse(bytes.data(), bytes.size()));
  RST_CHECK(m.events.size() == 1);
  RST_CHECK(m.events[0].tick == 16383);
}

RST_CASE(midi, parse_invalid) {
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(Tests::BasicTrack());
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, 480, tracks);
  MidiFile m;
  RST_CHECK(!m.Parse(bytes.data(), 8));       // обрезан
  bytes[0] = 'X';
  RST_CHECK(!m.Parse(bytes.data(), bytes.size()));
  bytes[0] = 'M';
  Kernel::Array<uint8_t> empty;
  RST_CHECK(!m.Parse(empty.data(), 0));
}

RST_CASE(midi, load_file) {
  Kernel::create_folder(Kernel::String(".rgs_tmp"));
  Kernel::Array<Kernel::Array<uint8_t>> tracks;
  tracks.push_back(Tests::BasicTrack());
  Kernel::Array<uint8_t> bytes = Tests::BuildSmf(0, 480, tracks);
  RST_REQUIRE(Tests::WriteTestFile(".rgs_tmp/test.mid", bytes));
  MidiFile m;
  RST_REQUIRE(m.Load(Kernel::String(".rgs_tmp/test.mid")));
  RST_CHECK(m.events.size() == 6);
  MidiFile missing;
  RST_CHECK(!missing.Load(Kernel::String(".rgs_tmp/no_such.mid")));
  Kernel::remove_folder(Kernel::String(".rgs_tmp/test.mid"));
}