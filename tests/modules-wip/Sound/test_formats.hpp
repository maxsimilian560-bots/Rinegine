/**
 * @file
 * @brief Тесты форматов: WAV (PCM 8/16/24/32, float, extensible),
 * стриминговые декодеры, OGG/Vorbis (вендоренный stb_vorbis), конвертеры.
 */

namespace Rinegine::Sound::Tests {

  /// Запись u16/u32 LE в байтовый буфер.
  inline void PutU16(Kernel::Array<uint8_t>& b, size_t off, uint16_t v) {
    b[off] = static_cast<uint8_t>(v & 0xFF);
    b[off + 1] = static_cast<uint8_t>(v >> 8);
  }
  inline void PutU32(Kernel::Array<uint8_t>& b, size_t off, uint32_t v) {
    for (int i = 0; i < 4; ++i) b[off + i] = static_cast<uint8_t>(v >> (8 * i));
  }
  inline void PutTag(Kernel::Array<uint8_t>& b, size_t off, const char* tag) {
    for (int i = 0; i < 4; ++i) b[off + i] = static_cast<uint8_t>(tag[i]);
  }

  /// Собрать WAV-байты (RIFF/fmt/data); extensible = формат 0xFFFE.
  inline Kernel::Array<uint8_t> MakeWav(uint16_t format, uint16_t bits,
      uint16_t channels, uint32_t rate, const Kernel::Array<uint8_t>& data,
      bool extensible = false) {
    const size_t fmt_size = extensible ? 40 : 16;
    const size_t data_pad = data.size() & 1;
    const size_t total = 12 + 8 + fmt_size + 8 + data.size() + data_pad;
    Kernel::Array<uint8_t> b;
    b.resize(total);
    for (size_t i = 0; i < total; ++i) b[i] = 0;
    PutTag(b, 0, "RIFF");
    PutU32(b, 4, static_cast<uint32_t>(total - 8));
    PutTag(b, 8, "WAVE");
    PutTag(b, 12, "fmt ");
    PutU32(b, 16, static_cast<uint32_t>(fmt_size));
    PutU16(b, 20, extensible ? 0xFFFE : format);
    PutU16(b, 22, channels);
    PutU32(b, 24, rate);
    const uint16_t align = static_cast<uint16_t>(channels * (bits / 8));
    PutU32(b, 28, rate * align);
    PutU16(b, 32, align);
    PutU16(b, 34, bits);
    if (extensible) {
      PutU16(b, 36, 22);            // cbSize
      PutU16(b, 38, bits);          // valid bits
      PutU32(b, 40, 3);             // channel mask L|R
      PutU16(b, 44, format);        // SubFormat GUID: код формата
      b[46] = 0x00; b[47] = 0x00; b[48] = 0x10; b[49] = 0x00;
      b[50] = 0x80; b[51] = 0x00; b[52] = 0x00; b[53] = 0xAA;
      b[54] = 0x00; b[55] = 0x38; b[56] = 0x9B; b[57] = 0x71;
    }
    const size_t data_hdr = 12 + 8 + fmt_size;
    PutTag(b, data_hdr, "data");
    PutU32(b, data_hdr + 4, static_cast<uint32_t>(data.size()));
    for (size_t i = 0; i < data.size(); ++i) b[data_hdr + 8 + i] = data[i];
    return b;
  }

  /// Записать байты во временный файл (Kernel::File, бинарно).
  inline bool WriteTemp(const Kernel::String& path,
                        const Kernel::Array<uint8_t>& bytes) {
    Kernel::Stream s = Kernel::File::open(path.c_str(),
      Kernel::File::FLAG::WRITE | Kernel::File::FLAG::CREATE |
      Kernel::File::FLAG::TRUNC | Kernel::File::FLAG::BINARY);
    if (Kernel::Flags::has(s.flags, Kernel::STREAM_ERROR)) return false;
    Kernel::StreamResult r = Kernel::File::write_raw(s.handle,
      bytes.data(), bytes.size());
    Kernel::File::close(s.handle);
    return r.ok() && r.bytes == bytes.size();
  }

  /// Байты s16 LE.
  inline Kernel::Array<uint8_t> S16Bytes(const int16_t* v, size_t n) {
    Kernel::Array<uint8_t> b;
    b.resize(n * 2);
    for (size_t i = 0; i < n; ++i) {
      b[i * 2] = static_cast<uint8_t>(v[i] & 0xFF);
      b[i * 2 + 1] = static_cast<uint8_t>((v[i] >> 8) & 0xFF);
    }
    return b;
  }

  /// Путь тестового OGG-ассета (от корня фреймворка).
  inline const char* OggAsset() {
    return "tests/modules-wip/Sound/assets/test_tone.ogg";
  }

  // --- Синтез MP3/FLAC-ассетов в коде (без системных энкодеров) ---

  /// FLAC CRC-8 (полином 0x07, init 0).
  inline uint8_t FlacCrc8(const uint8_t* d, size_t n) {
    uint8_t c = 0;
    for (size_t i = 0; i < n; ++i) {
      c ^= d[i];
      for (int k = 0; k < 8; ++k)
        c = (c & 0x80) ? static_cast<uint8_t>((c << 1) ^ 0x07)
                       : static_cast<uint8_t>(c << 1);
    }
    return c;
  }

  /// FLAC CRC-16 (полином 0x8005, init 0, non-reflected).
  inline uint16_t FlacCrc16(const uint8_t* d, size_t n) {
    uint16_t c = 0;
    for (size_t i = 0; i < n; ++i) {
      c ^= static_cast<uint16_t>(d[i] << 8);
      for (int k = 0; k < 8; ++k)
        c = (c & 0x8000) ? static_cast<uint16_t>((c << 1) ^ 0x8005)
                         : static_cast<uint16_t>(c << 1);
    }
    return c;
  }

  /// Побитовая запись (big-endian) в байтовый буфер, выровненный по байту.
  struct FlacBitWriter {
    Kernel::Array<uint8_t>& b;
    uint32_t acc = 0;
    int n = 0;
    explicit FlacBitWriter(Kernel::Array<uint8_t>& out) : b(out) {}
    void Write(uint32_t v, int bits) {
      acc = (acc << bits) | (v & ((1u << bits) - 1));
      n += bits;
      while (n >= 8) { n -= 8; b.push_back(static_cast<uint8_t>(acc >> n)); }
    }
    void Flush() {
      if (n > 0) { b.push_back(static_cast<uint8_t>(acc << (8 - n))); n = 0; acc = 0; }
    }
  };

  /// Собрать валидный FLAC-поток: STREAMINFO + один кадр с VERBATIM-сабфреймами
  /// (lossless). interleaved s16, 16 бит, channels 1/2, N кадров на канал.
  inline Kernel::Array<uint8_t> MakeFlac(const Kernel::Array<int16_t>& inter,
                                         uint32_t rate, uint32_t channels) {
    const uint32_t N = channels ? static_cast<uint32_t>(inter.size() / channels) : 0;
    Kernel::Array<uint8_t> out;
    out.push_back('f'); out.push_back('L'); out.push_back('a'); out.push_back('C');
    out.push_back(0x80); out.push_back(0); out.push_back(0); out.push_back(34);
    auto p16 = [&](uint16_t v) {
      out.push_back(static_cast<uint8_t>(v >> 8));
      out.push_back(static_cast<uint8_t>(v & 0xFF));
    };
    auto p24 = [&](uint32_t v) {
      out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
      out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
      out.push_back(static_cast<uint8_t>(v & 0xFF));
    };
    p16(static_cast<uint16_t>(N)); p16(static_cast<uint16_t>(N));
    p24(0); p24(0);
    const uint64_t v = (static_cast<uint64_t>(rate) << 44)
                     | (static_cast<uint64_t>(channels - 1) << 41)
                     | (static_cast<uint64_t>(16 - 1) << 36)
                     | static_cast<uint64_t>(N);
    for (int i = 7; i >= 0; --i) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
    for (int i = 0; i < 16; ++i) out.push_back(0); // MD5 (не проверяется)

    Kernel::Array<uint8_t> fr;
    fr.push_back(0xFF); fr.push_back(0xF8);        // sync + fixed blocksize
    fr.push_back(0x70);                            // blocksize code 0111, rate из STREAMINFO
    const uint32_t chcode = (channels == 1) ? 0u : 1u;
    fr.push_back(static_cast<uint8_t>(chcode << 4)); // channels, sample size из STREAMINFO
    fr.push_back(0x00);                            // UTF-8 frame number 0
    fr.push_back(static_cast<uint8_t>((N - 1) >> 8));
    fr.push_back(static_cast<uint8_t>((N - 1) & 0xFF));
    fr.push_back(FlacCrc8(fr.data(), fr.size()));

    FlacBitWriter bw(fr);
    for (uint32_t c = 0; c < channels; ++c) {
      bw.Write(0, 1); bw.Write(1, 6); bw.Write(0, 1); // VERBATIM subframe (0x02)
      for (uint32_t i = 0; i < N; ++i)
        bw.Write(static_cast<uint16_t>(inter[i * channels + c]), 16);
    }
    bw.Flush();
    const uint16_t c16 = FlacCrc16(fr.data(), fr.size());
    fr.push_back(static_cast<uint8_t>(c16 >> 8));
    fr.push_back(static_cast<uint8_t>(c16 & 0xFF));
    for (size_t i = 0; i < fr.size(); ++i) out.push_back(fr[i]);
    return out;
  }

  /// Собрать N валидных silent-кадров MPEG1 Layer3 (128k, 44100, stereo,
  /// 1152 кадра на кадр, side info обнулён → тишина). Для проверки plumbing.
  inline Kernel::Array<uint8_t> MakeMp3Silence(uint32_t nframes) {
    Kernel::Array<uint8_t> out;
    for (uint32_t f = 0; f < nframes; ++f) {
      out.push_back(0xFF); out.push_back(0xFB); out.push_back(0x90); out.push_back(0x00);
      for (int i = 0; i < 417 - 4; ++i) out.push_back(0);
    }
    return out;
  }

  /// Синусоидальный тон (interleaved s16): freqL на канал 0, freqR на канал 1.
  inline Kernel::Array<int16_t> MakeTone(uint32_t frames, uint32_t channels,
                                         uint32_t rate, float freqL, float freqR,
                                         float amp) {
    Kernel::Array<int16_t> v;
    v.resize(frames * channels);
    for (uint32_t i = 0; i < frames; ++i) {
      const float t = static_cast<float>(i) / static_cast<float>(rate);
      const float l = amp * __builtin_sinf(2.0f * Sound::Pi * freqL * t);
      v[i * channels] = static_cast<int16_t>(l * 32767.0f);
      if (channels == 2) {
        const float r = amp * __builtin_sinf(2.0f * Sound::Pi * freqR * t);
        v[i * channels + 1] = static_cast<int16_t>(r * 32767.0f);
      }
    }
    return v;
  }

} // namespace Rinegine::Sound::Tests

RST_CASE(formats, wav_s16_stereo) {
  const int16_t vals[8] = { 0, 0, 16384, -16384, -16384, 16384, 32767, -32768 };
  auto bytes = Tests::MakeWav(1, 16, 2, 44100, Tests::S16Bytes(vals, 8));
  AudioClip clip;
  RST_REQUIRE(ParseWav(bytes.data(), bytes.size(), clip));
  RST_CHECK(clip.sample_rate == 44100);
  RST_CHECK(clip.channels == 2);
  RST_CHECK(clip.FrameCount() == 4);
  RST_CHECK(Near(clip.samples[2], 0.5f, 1e-3f));
  RST_CHECK(Near(clip.samples[3], -0.5f, 1e-3f));
  RST_CHECK(Near(clip.samples[6], 1.0f, 1e-3f));
  RST_CHECK(Near(clip.samples[7], -1.0f, 1e-3f));
}

RST_CASE(formats, wav_u8) {
  Kernel::Array<uint8_t> data;
  data.resize(4);
  data[0] = 128; data[1] = 255; data[2] = 0; data[3] = 64;
  auto bytes = Tests::MakeWav(1, 8, 1, 22050, data);
  AudioClip clip;
  RST_REQUIRE(ParseWav(bytes.data(), bytes.size(), clip));
  RST_CHECK(clip.channels == 1);
  RST_CHECK(clip.FrameCount() == 4);
  RST_CHECK(Near(clip.samples[0], 0.0f));
  RST_CHECK(Near(clip.samples[1], 127.0f / 128.0f, 1e-3f));
  RST_CHECK(Near(clip.samples[2], -1.0f));
  RST_CHECK(Near(clip.samples[3], -0.5f));
}

RST_CASE(formats, wav_s24) {
  Kernel::Array<uint8_t> data;
  data.resize(9);
  // 0x7FFFFF (max), 0x800000 (min), 0x400000 (0.5)
  const uint32_t vals[3] = { 0x7FFFFF, 0x800000, 0x400000 };
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      data[i * 3 + j] = static_cast<uint8_t>(vals[i] >> (8 * j));
  auto bytes = Tests::MakeWav(1, 24, 1, 48000, data);
  AudioClip clip;
  RST_REQUIRE(ParseWav(bytes.data(), bytes.size(), clip));
  RST_CHECK(Near(clip.samples[0], 1.0f, 1e-3f));
  RST_CHECK(Near(clip.samples[1], -1.0f, 1e-3f));
  RST_CHECK(Near(clip.samples[2], 0.5f, 1e-3f));
}

RST_CASE(formats, wav_s32) {
  const int32_t vals[3] = { 2147483647, -2147483647 - 1, 1073741824 };
  Kernel::Array<uint8_t> data;
  data.resize(12);
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 4; ++j)
      data[i * 4 + j] = static_cast<uint8_t>(
        static_cast<uint32_t>(vals[i]) >> (8 * j));
  auto bytes = Tests::MakeWav(1, 32, 1, 48000, data);
  AudioClip clip;
  RST_REQUIRE(ParseWav(bytes.data(), bytes.size(), clip));
  RST_CHECK(Near(clip.samples[0], 1.0f, 1e-3f));
  RST_CHECK(Near(clip.samples[1], -1.0f, 1e-3f));
  RST_CHECK(Near(clip.samples[2], 0.5f, 1e-3f));
}

RST_CASE(formats, wav_float32) {
  const float vals[2] = { 0.5f, -0.25f };
  Kernel::Array<uint8_t> data;
  data.resize(8);
  __builtin_memcpy(data.data(), vals, 8);
  auto bytes = Tests::MakeWav(3, 32, 1, 48000, data);
  AudioClip clip;
  RST_REQUIRE(ParseWav(bytes.data(), bytes.size(), clip));
  RST_CHECK(Near(clip.samples[0], 0.5f));
  RST_CHECK(Near(clip.samples[1], -0.25f));
}

RST_CASE(formats, wav_extensible) {
  const int16_t vals[2] = { 16384, -16384 };
  auto bytes = Tests::MakeWav(1, 16, 2, 44100, Tests::S16Bytes(vals, 2), true);
  AudioClip clip;
  RST_REQUIRE(ParseWav(bytes.data(), bytes.size(), clip));
  RST_CHECK(clip.channels == 2);
  RST_CHECK(Near(clip.samples[0], 0.5f, 1e-3f));
  RST_CHECK(Near(clip.samples[1], -0.5f, 1e-3f));
}

RST_CASE(formats, wav_bad) {
  AudioClip clip;
  const uint8_t garbage[8] = { 'N', 'O', 'P', 'E', 0, 0, 0, 0 };
  RST_CHECK(!ParseWav(garbage, 8, clip));
  const int16_t vals[2] = { 1, 2 };
  auto bytes = Tests::MakeWav(1, 16, 1, 44100, Tests::S16Bytes(vals, 2));
  RST_CHECK(!ParseWav(bytes.data(), 20, clip)); // обрезанный
  RST_CHECK(!ParseWav(nullptr, 0, clip));
}

RST_CASE(formats, wav_decoder_stream) {
  // 100 кадров стерео s16: рампа.
  Kernel::Array<int16_t> vals;
  vals.resize(200);
  for (int i = 0; i < 200; ++i) vals[i] = static_cast<int16_t>(i * 100);
  auto bytes = Tests::MakeWav(1, 16, 2, 48000,
    Tests::S16Bytes(vals.data(), 200));
  const Kernel::String path = "/tmp/rg_sound_tests_stream.wav";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  WavDecoder dec;
  RST_REQUIRE(dec.Open(path));
  RST_CHECK(dec.sample_rate() == 48000);
  RST_CHECK(dec.channels() == 2);
  RST_CHECK(dec.frame_count() == 100);

  float buf[64 * 2];
  const uint32_t got1 = dec.Read(buf, 64);
  RST_CHECK(got1 == 64);
  RST_CHECK(Near(buf[0], 0.0f, 1e-3f));
  RST_CHECK(Near(buf[2], 200.0f / 32768.0f, 1e-3f)); // кадр 1, L = 2*100
  const uint32_t got2 = dec.Read(buf, 64);
  RST_CHECK(got2 == 36); // остаток
  RST_CHECK(dec.Read(buf, 64) == 0); // EOF
  RST_REQUIRE(dec.Seek(0));
  RST_CHECK(dec.Read(buf, 64) == 64);
  RST_CHECK(Near(buf[0], 0.0f, 1e-3f));
  RST_CHECK(!dec.Seek(101));
}

RST_CASE(formats, conversions) {
  const int16_t s16[3] = { 0, 16384, -32768 };
  float f[3];
  S16ToFloat(s16, f, 3);
  RST_CHECK(Near(f[1], 0.5f, 1e-3f));
  RST_CHECK(Near(f[2], -1.0f));
  int16_t back[3];
  FloatToS16(f, back, 3);
  RST_CHECK(back[0] == 0);
  RST_CHECK(back[1] >= 16383 && back[1] <= 16384);

  const float mono[3] = { 0.1f, 0.2f, 0.3f };
  float stereo[6];
  MonoToStereo(mono, stereo, 3);
  RST_CHECK(Near(stereo[0], 0.1f) && Near(stereo[1], 0.1f));
  float mono2[3];
  StereoToMono(stereo, mono2, 3);
  RST_CHECK(Near(mono2[2], 0.3f));
}

RST_CASE(formats, ogg_decode) {
  AudioClip clip;
  RST_REQUIRE(LoadOgg(Kernel::String(Tests::OggAsset()), clip));
  RST_CHECK(clip.sample_rate == 44100);
  RST_CHECK(clip.channels == 2);
  RST_CHECK(clip.FrameCount() >= 22000 && clip.FrameCount() <= 22100);
  // Левый канал — 440 Гц, правый — 880 Гц (lossy, но пики различимы).
  const uint32_t n = static_cast<uint32_t>(clip.FrameCount());
  const float l440 = Tests::Goertzel(clip.samples.data(), n, 2, 0, 440, 44100);
  const float l880 = Tests::Goertzel(clip.samples.data(), n, 2, 0, 880, 44100);
  const float r880 = Tests::Goertzel(clip.samples.data(), n, 2, 1, 880, 44100);
  const float r440 = Tests::Goertzel(clip.samples.data(), n, 2, 1, 440, 44100);
  RST_CHECK(l440 > l880 * 2.0f);
  RST_CHECK(r880 > r440 * 2.0f);
  RST_CHECK(l440 > 0.1f);
}

RST_CASE(formats, ogg_decoder_stream) {
  OggDecoder dec;
  RST_REQUIRE(dec.Open(Kernel::String(Tests::OggAsset())));
  RST_CHECK(dec.sample_rate() == 44100);
  RST_CHECK(dec.channels() == 2);
  RST_CHECK(dec.frame_count() >= 22000 && dec.frame_count() <= 22100);
  float buf[1024 * 2];
  uint64_t total = 0;
  uint32_t got;
  while ((got = dec.Read(buf, 1024)) > 0) total += got;
  RST_CHECK(total >= 22000 && total <= 22100);
  RST_REQUIRE(dec.Seek(0));
  RST_CHECK(dec.Read(buf, 1024) == 1024);
}

RST_CASE(formats, load_audio_dispatch) {
  const int16_t vals[2] = { 16384, -16384 };
  auto bytes = Tests::MakeWav(1, 16, 1, 48000, Tests::S16Bytes(vals, 2));
  const Kernel::String wav_path = "/tmp/rg_sound_tests_dispatch.wav";
  RST_REQUIRE(Tests::WriteTemp(wav_path, bytes));

  AudioClip a, b;
  RST_REQUIRE(LoadAudio(wav_path, a));
  RST_CHECK(a.channels == 1 && a.FrameCount() == 2);
  RST_REQUIRE(LoadAudio(Kernel::String(Tests::OggAsset()), b));
  RST_CHECK(b.channels == 2 && b.sample_rate == 44100);

  Decoder* dec = OpenDecoder(Kernel::String(Tests::OggAsset()));
  RST_REQUIRE(dec != nullptr);
  RST_CHECK(dec->sample_rate() == 44100);
  delete dec;
  dec = OpenDecoder(wav_path);
  RST_REQUIRE(dec != nullptr);
  RST_CHECK(dec->channels() == 1);
  delete dec;
  RST_CHECK(OpenDecoder(Kernel::String("/tmp/rg_no_such_file.ogg")) == nullptr);
}

RST_CASE(formats, flac_decode_tone) {
  // Lossless: синтезируем тон 440 Гц и проверяем точное совпадение сэмплов.
  auto tone = Tests::MakeTone(1024, 1, 44100, 440, 0, 0.36f);
  auto bytes = Tests::MakeFlac(tone, 44100, 1);
  const Kernel::String path = "/tmp/rg_sound_tests_tone.flac";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  AudioClip clip;
  RST_REQUIRE(LoadFlac(path, clip));
  RST_CHECK(clip.sample_rate == 44100);
  RST_CHECK(clip.channels == 1);
  RST_CHECK(clip.FrameCount() == 1024);
  bool exact = true;
  for (uint32_t i = 0; i < 1024; ++i)
    if (!Near(clip.samples[i], tone[i] / 32768.0f, 1e-4f)) exact = false;
  RST_CHECK(exact);
  const float g440 = Tests::Goertzel(clip.samples.data(), 1024, 1, 0, 440, 44100);
  const float g880 = Tests::Goertzel(clip.samples.data(), 1024, 1, 0, 880, 44100);
  RST_CHECK(g440 > g880 * 2.0f);
  RST_CHECK(g440 > 0.1f);
}

RST_CASE(formats, flac_stereo) {
  // Stereo: L = 440 Гц, R = 880 Гц (lossless, пики различимы по каналам).
  auto tone = Tests::MakeTone(2048, 2, 44100, 440, 880, 0.36f);
  auto bytes = Tests::MakeFlac(tone, 44100, 2);
  const Kernel::String path = "/tmp/rg_sound_tests_stereo.flac";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  AudioClip clip;
  RST_REQUIRE(LoadFlac(path, clip));
  RST_CHECK(clip.channels == 2);
  RST_CHECK(clip.FrameCount() == 2048);
  const float l440 = Tests::Goertzel(clip.samples.data(), 2048, 2, 0, 440, 44100);
  const float l880 = Tests::Goertzel(clip.samples.data(), 2048, 2, 0, 880, 44100);
  const float r880 = Tests::Goertzel(clip.samples.data(), 2048, 2, 1, 880, 44100);
  const float r440 = Tests::Goertzel(clip.samples.data(), 2048, 2, 1, 440, 44100);
  RST_CHECK(l440 > l880 * 2.0f);
  RST_CHECK(r880 > r440 * 2.0f);
}

RST_CASE(formats, flac_decoder_stream) {
  auto tone = Tests::MakeTone(1024, 1, 44100, 440, 0, 0.36f);
  auto bytes = Tests::MakeFlac(tone, 44100, 1);
  const Kernel::String path = "/tmp/rg_sound_tests_stream.flac";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  FlacDecoder dec;
  RST_REQUIRE(dec.Open(path));
  RST_CHECK(dec.sample_rate() == 44100);
  RST_CHECK(dec.channels() == 1);
  RST_CHECK(dec.frame_count() == 1024);
  float buf[256];
  uint64_t total = 0;
  uint32_t got;
  while ((got = dec.Read(buf, 256)) > 0) total += got;
  RST_CHECK(total == 1024);
  RST_CHECK(dec.Read(buf, 256) == 0); // EOF
  RST_REQUIRE(dec.Seek(0));
  RST_CHECK(dec.Read(buf, 256) == 256);
  RST_REQUIRE(dec.Seek(512));
  RST_CHECK(dec.Read(buf, 256) == 256);
}

RST_CASE(formats, mp3_decode_silence) {
  auto bytes = Tests::MakeMp3Silence(3);
  const Kernel::String path = "/tmp/rg_sound_tests_silence.mp3";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  AudioClip clip;
  RST_REQUIRE(LoadMp3(path, clip));
  RST_CHECK(clip.sample_rate == 44100);
  RST_CHECK(clip.channels == 2);
  RST_CHECK(clip.FrameCount() == 3456); // 3 * 1152
  float maxabs = 0;
  for (size_t i = 0; i < clip.samples.size(); ++i) {
    const float a = clip.samples[i] < 0 ? -clip.samples[i] : clip.samples[i];
    if (a > maxabs) maxabs = a;
  }
  RST_CHECK(maxabs < 1e-3f); // тишина
}

RST_CASE(formats, mp3_decoder_stream) {
  auto bytes = Tests::MakeMp3Silence(3);
  const Kernel::String path = "/tmp/rg_sound_tests_stream.mp3";
  RST_REQUIRE(Tests::WriteTemp(path, bytes));

  Mp3Decoder dec;
  RST_REQUIRE(dec.Open(path));
  RST_CHECK(dec.sample_rate() == 44100);
  RST_CHECK(dec.channels() == 2);
  RST_CHECK(dec.frame_count() == 3456);
  float buf[1152 * 2];
  RST_CHECK(dec.Read(buf, 1152) == 1152);
  uint64_t total = 1152;
  uint32_t got;
  while ((got = dec.Read(buf, 1152)) > 0) total += got;
  RST_CHECK(total == 3456);
  RST_CHECK(dec.Read(buf, 1152) == 0); // EOF
  RST_REQUIRE(dec.Seek(0));
  RST_CHECK(dec.Read(buf, 1152) == 1152);
}

RST_CASE(formats, mp3_flac_bad) {
  const uint8_t garbage[8] = { 'N', 'O', 'P', 'E', 0, 0, 0, 0 };
  Kernel::Array<uint8_t> g;
  g.resize(8);
  for (int i = 0; i < 8; ++i) g[i] = garbage[i];
  const Kernel::String mp3p = "/tmp/rg_sound_tests_bad.mp3";
  const Kernel::String flacp = "/tmp/rg_sound_tests_bad.flac";
  RST_REQUIRE(Tests::WriteTemp(mp3p, g));
  RST_REQUIRE(Tests::WriteTemp(flacp, g));
  AudioClip clip;
  RST_CHECK(!LoadMp3(mp3p, clip));
  RST_CHECK(!LoadFlac(flacp, clip));
  RST_CHECK(OpenDecoder(mp3p) == nullptr);
  RST_CHECK(OpenDecoder(flacp) == nullptr);
}

RST_CASE(formats, load_audio_dispatch_mp3_flac) {
  auto flac = Tests::MakeFlac(Tests::MakeTone(512, 1, 44100, 440, 0, 0.3f), 44100, 1);
  auto mp3 = Tests::MakeMp3Silence(2);
  const Kernel::String flacp = "/tmp/rg_sound_tests_disp.flac";
  const Kernel::String mp3p = "/tmp/rg_sound_tests_disp.mp3";
  RST_REQUIRE(Tests::WriteTemp(flacp, flac));
  RST_REQUIRE(Tests::WriteTemp(mp3p, mp3));

  AudioClip a, b;
  RST_REQUIRE(LoadAudio(flacp, a));
  RST_CHECK(a.channels == 1 && a.FrameCount() == 512);
  RST_REQUIRE(LoadAudio(mp3p, b));
  RST_CHECK(b.channels == 2 && b.FrameCount() == 2304);

  Decoder* dec = OpenDecoder(flacp);
  RST_REQUIRE(dec != nullptr);
  RST_CHECK(dec->sample_rate() == 44100);
  delete dec;
  dec = OpenDecoder(mp3p);
  RST_REQUIRE(dec != nullptr);
  RST_CHECK(dec->channels() == 2);
  delete dec;
}