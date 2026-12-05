#pragma once
/**
 * @file
 * @brief Тесты SF2-парсера: минимальный SoundFont собирается прямо в тесте
 * (RIFF/sfbk, sdta/smpl, pdta-чанки), проверяются пресеты/зоны/генераторы,
 * диапазоны key/vel, относительные пресетные генераторы, лупы, Load/Parse.
 */

namespace Rinegine::Sound::Tests {

  /// Опции сборщика тестового SF2 (один пресет/инструмент/сэмпл).
  struct Sf2Opts {
    uint32_t samples = 4800;   ///< 0.1 с синуса 440 Гц @ 48000
    bool loop = false;
    int key_lo = -1, key_hi = -1;
    int vel_lo = -1, vel_hi = -1;
    int inst_atten = -1;       ///< centibels
    int preset_atten = -1;
    int attack_tc = -32768;    ///< timecents (Unset)
    int sustain_cb = -32768;
    int pan = -32768;          ///< 0.1%
    uint16_t bank = 0, program = 0;
  };

  inline void PutName20(Kernel::Array<uint8_t>& v, const char* name) {
    bool end = false;
    for (int i = 0; i < 20; ++i) {
      if (!end && name[i] == 0) end = true; // не читать за NUL литерала
      v.push_back(end ? 0 : static_cast<uint8_t>(name[i]));
    }
  }
  inline void PutGen(Kernel::Array<uint8_t>& v, uint16_t oper, int16_t amount) {
    PutU16(v, oper);
    PutU16(v, static_cast<uint16_t>(amount));
  }

  /// Минимальный валидный SF2: синус 440 Гц, root 69, rate 48000.
  inline Kernel::Array<uint8_t> BuildTestSf2(const Sf2Opts& o = {}) {
    // sdta: smpl
    Kernel::Array<uint8_t> smpl;
    for (uint32_t i = 0; i < o.samples; ++i) {
      const float s = 0.8f * __builtin_sinf(2.0f * Pi * 440.0f * i / 48000.0f);
      PutU16(smpl, static_cast<uint16_t>(static_cast<int16_t>(s * 32767.0f)));
    }
    Kernel::Array<uint8_t> sdta;
    PutChunk(sdta, "smpl", smpl);

    // igen: sampleID + опциональные генераторы + терминальный
    Kernel::Array<uint8_t> igen;
    PutGen(igen, 53, 0);
    if (o.key_lo >= 0) PutGen(igen, 43, static_cast<int16_t>(o.key_lo | (o.key_hi << 8)));
    if (o.vel_lo >= 0) PutGen(igen, 44, static_cast<int16_t>(o.vel_lo | (o.vel_hi << 8)));
    if (o.inst_atten >= 0) PutGen(igen, 48, static_cast<int16_t>(o.inst_atten));
    if (o.attack_tc != -32768) PutGen(igen, 34, static_cast<int16_t>(o.attack_tc));
    if (o.sustain_cb != -32768) PutGen(igen, 37, static_cast<int16_t>(o.sustain_cb));
    if (o.pan != -32768) PutGen(igen, 17, static_cast<int16_t>(o.pan));
    if (o.loop) PutGen(igen, 54, 1);
    PutGen(igen, 0, 0);
    Kernel::Array<uint8_t> ibag;
    PutU16(ibag, 0); PutU16(ibag, 0);
    PutU16(ibag, static_cast<uint16_t>(igen.size() / 4)); PutU16(ibag, 0);
    Kernel::Array<uint8_t> inst;
    PutName20(inst, "TestInst"); PutU16(inst, 0);
    PutName20(inst, "EOI"); PutU16(inst, 1);
    Kernel::Array<uint8_t> imod;
    for (int i = 0; i < 10; ++i) imod.push_back(0);

    // pgen: instrument + опциональный attenuation + терминальный
    Kernel::Array<uint8_t> pgen;
    PutGen(pgen, 41, 0);
    if (o.preset_atten >= 0) PutGen(pgen, 48, static_cast<int16_t>(o.preset_atten));
    PutGen(pgen, 0, 0);
    Kernel::Array<uint8_t> pbag;
    PutU16(pbag, 0); PutU16(pbag, 0);
    PutU16(pbag, static_cast<uint16_t>(pgen.size() / 4)); PutU16(pbag, 0);
    Kernel::Array<uint8_t> phdr;
    PutName20(phdr, "TestPreset");
    PutU16(phdr, o.program); PutU16(phdr, o.bank); PutU16(phdr, 0);
    PutU32(phdr, 0); PutU32(phdr, 0); PutU32(phdr, 0);
    PutName20(phdr, "EOP");
    PutU16(phdr, 0); PutU16(phdr, 0); PutU16(phdr, 1);
    PutU32(phdr, 0); PutU32(phdr, 0); PutU32(phdr, 0);
    Kernel::Array<uint8_t> pmod;
    for (int i = 0; i < 10; ++i) pmod.push_back(0);

    // shdr: сэмпл + EOS
    Kernel::Array<uint8_t> shdr;
    PutName20(shdr, "Sine");
    PutU32(shdr, 0); PutU32(shdr, o.samples);
    PutU32(shdr, 0); PutU32(shdr, o.loop ? o.samples : 0);
    PutU32(shdr, 48000);
    shdr.push_back(69); shdr.push_back(0);
    PutU16(shdr, 0); PutU16(shdr, 1);
    PutName20(shdr, "EOS");
    for (int i = 0; i < 26; ++i) shdr.push_back(0);

    Kernel::Array<uint8_t> pdta;
    PutChunk(pdta, "phdr", phdr);
    PutChunk(pdta, "pbag", pbag);
    PutChunk(pdta, "pmod", pmod);
    PutChunk(pdta, "pgen", pgen);
    PutChunk(pdta, "inst", inst);
    PutChunk(pdta, "ibag", ibag);
    PutChunk(pdta, "imod", imod);
    PutChunk(pdta, "igen", igen);
    PutChunk(pdta, "shdr", shdr);

    Kernel::Array<uint8_t> v;
    PutTag(v, "RIFF");
    PutU32(v, 0); // размер — патчится ниже
    PutTag(v, "sfbk");
    Kernel::Array<uint8_t> sdta_list;
    PutTag(sdta_list, "sdta");
    for (size_t i = 0; i < sdta.size(); ++i) sdta_list.push_back(sdta[i]);
    PutChunk(v, "LIST", sdta_list);
    Kernel::Array<uint8_t> pdta_list;
    PutTag(pdta_list, "pdta");
    for (size_t i = 0; i < pdta.size(); ++i) pdta_list.push_back(pdta[i]);
    PutChunk(v, "LIST", pdta_list);
    const uint32_t total = static_cast<uint32_t>(v.size() - 8);
    v[4] = static_cast<uint8_t>(total & 0xFF);
    v[5] = static_cast<uint8_t>((total >> 8) & 0xFF);
    v[6] = static_cast<uint8_t>((total >> 16) & 0xFF);
    v[7] = static_cast<uint8_t>((total >> 24) & 0xFF);
    return v;
  }

} // namespace Rinegine::Sound::Tests

RST_CASE(soundfont, parse_minimal) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  RST_CHECK(font.preset_count() == 1);
  RST_CHECK(font.sample_count() == 1);
  RST_CHECK(font.pcm_samples() == 4800);
  RST_CHECK(font.preset(0).program == 0);
  const Sf2Preset* p = font.FindPreset(0, 0);
  RST_REQUIRE(p != nullptr);
  RST_CHECK(p->name == "TestPreset");
  RST_CHECK(font.FindPreset(0, 5) == nullptr);
  Kernel::Array<Sf2RenderZone> zones;
  font.ZonesFor(*p, 69, 100, zones);
  RST_REQUIRE(zones.size() == 1);
  RST_CHECK(zones[0].data != nullptr);
  RST_CHECK(zones[0].root == 69);
  RST_CHECK(zones[0].rate == 48000);
  RST_CHECK(zones[0].start == 0 && zones[0].end == 4800);
  RST_CHECK(zones[0].modes == 0);
  RST_CHECK(Near(zones[0].sustain_level, 1.0f));
}

RST_CASE(soundfont, zone_defaults) {
  // Публичные структуры зон/сэмплов/инструментов: значения по умолчанию.
  Sf2Zone z;
  RST_CHECK(z.sample == -1 && z.instrument == -1);
  RST_CHECK(z.key_lo == 0 && z.key_hi == 127);
  RST_CHECK(z.vel_lo == 0 && z.vel_hi == 127);
  RST_CHECK(z.coarse == Sf2Zone::Unset && z.attack == Sf2Zone::Unset);
  Sf2Sample s;
  RST_CHECK(s.root == 60 && s.rate == 44100 && s.correction == 0);
  Sf2Instrument in;
  RST_CHECK(in.zones.size() == 0);
  Sf2RenderZone r;
  RST_CHECK(r.data == nullptr && r.modes == 0 && Near(r.sustain_level, 1.0f));
}

RST_CASE(soundfont, key_velocity_ranges) {
  Tests::Sf2Opts o;
  o.key_lo = 60; o.key_hi = 72;
  o.vel_lo = 40; o.vel_hi = 127;
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  const Sf2Preset* p = font.FindPreset(0, 0);
  RST_REQUIRE(p != nullptr);
  Kernel::Array<Sf2RenderZone> zones;
  font.ZonesFor(*p, 65, 100, zones);
  RST_CHECK(zones.size() == 1);
  font.ZonesFor(*p, 80, 100, zones);
  RST_CHECK(zones.size() == 0); // вне keyRange
  font.ZonesFor(*p, 59, 100, zones);
  RST_CHECK(zones.size() == 0);
  font.ZonesFor(*p, 65, 20, zones);
  RST_CHECK(zones.size() == 0); // вне velRange
}

RST_CASE(soundfont, generators_physical) {
  Tests::Sf2Opts o;
  o.inst_atten = 60;      // 6 dB
  o.pan = 500;            // +0.5
  o.attack_tc = 0;        // 1 с
  o.sustain_cb = 200;     // 20 dB → 0.1
  o.loop = true;
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  const Sf2Preset* p = font.FindPreset(0, 0);
  RST_REQUIRE(p != nullptr);
  Kernel::Array<Sf2RenderZone> zones;
  font.ZonesFor(*p, 69, 100, zones);
  RST_REQUIRE(zones.size() == 1);
  RST_CHECK(Near(zones[0].attenuation_db, 6.0f));
  RST_CHECK(Near(zones[0].pan, 0.5f));
  RST_CHECK(Near(zones[0].attack_s, 1.0f, 1e-3f));
  RST_CHECK(Near(zones[0].sustain_level, 0.1f, 1e-3f));
  RST_CHECK(zones[0].modes == 1);
  RST_CHECK(zones[0].loop_start == 0 && zones[0].loop_end == 4800);
}

RST_CASE(soundfont, preset_relative_attenuation) {
  Tests::Sf2Opts o;
  o.inst_atten = 60;
  o.preset_atten = 30;
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  const Sf2Preset* p = font.FindPreset(0, 0);
  RST_REQUIRE(p != nullptr);
  Kernel::Array<Sf2RenderZone> zones;
  font.ZonesFor(*p, 69, 100, zones);
  RST_REQUIRE(zones.size() == 1);
  RST_CHECK(Near(zones[0].attenuation_db, 9.0f)); // 6 + 3 dB
}

RST_CASE(soundfont, bank_program_lookup) {
  Tests::Sf2Opts o;
  o.bank = 1; o.program = 3;
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2(o);
  SoundFont font;
  RST_REQUIRE(font.Parse(bytes.data(), bytes.size()));
  RST_CHECK(font.FindPreset(1, 3) != nullptr);
  RST_CHECK(font.FindPreset(0, 3) == nullptr); // банк 0 отсутствует
  RST_CHECK(font.FindPreset(1, 4) == nullptr);
}

RST_CASE(soundfont, load_file) {
  Kernel::create_folder(Kernel::String(".rgs_tmp"));
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  RST_REQUIRE(Tests::WriteTestFile(".rgs_tmp/test.sf2", bytes));
  SoundFont font;
  RST_REQUIRE(font.Load(Kernel::String(".rgs_tmp/test.sf2")));
  RST_CHECK(font.preset_count() == 1);
  SoundFont missing;
  RST_CHECK(!missing.Load(Kernel::String(".rgs_tmp/no_such.sf2")));
  Kernel::remove_folder(Kernel::String(".rgs_tmp/test.sf2"));
}

RST_CASE(soundfont, parse_invalid) {
  Kernel::Array<uint8_t> bytes = Tests::BuildTestSf2();
  SoundFont font;
  RST_CHECK(!font.Parse(bytes.data(), 8));      // обрезан
  bytes[0] = 'X';
  RST_CHECK(!font.Parse(bytes.data(), bytes.size()));
  bytes[0] = 'R';
  bytes[8] = 'X';                                // не sfbk
  RST_CHECK(!font.Parse(bytes.data(), bytes.size()));
  Kernel::Array<uint8_t> empty;
  RST_CHECK(!font.Parse(empty.data(), 0));
}