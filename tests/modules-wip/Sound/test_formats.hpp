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