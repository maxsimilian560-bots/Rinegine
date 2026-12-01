#pragma once
/**
 * @file
 * @brief OGG/Vorbis через вендоренный stb_vorbis (public domain):
 * полная загрузка (LoadOgg) и стриминговый OggDecoder.
 *
 * stb_vorbis подключён в include/include.hpp: в TU библиотеки — с
 * реализацией, в пользовательских TU — декларации (STB_VORBIS_HEADER_ONLY).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  /**
   * @brief Стриминговый OGG/Vorbis-декодер. Байты файла держатся в памяти
   * (stb_vorbis_open_memory), декодирование — порциями при Read.
   * Не потокобезопасен: вызывать из одного потока (поток микшера).
   */
  class OggDecoder : public Decoder {
    Kernel::Array<uint8_t> bytes_;
    stb_vorbis* vorbis_ = nullptr;
    uint32_t rate_ = 0, channels_ = 0;
    uint64_t frames_ = 0;

  public:
    OggDecoder() = default;
    ~OggDecoder() override { Close(); }

    OggDecoder(const OggDecoder&) = delete;
    OggDecoder& operator=(const OggDecoder&) = delete;

    /// Открыть файл; false = не OGG/ошибка декодера.
    bool Open(const Kernel::String& path) {
      Close();
      if (!LoadBinaryFile(path, bytes_)) return false;
      int err = 0;
      vorbis_ = stb_vorbis_open_memory(bytes_.data(),
        static_cast<int>(bytes_.size()), &err, nullptr);
      if (!vorbis_) { bytes_.clear(); return false; }
      stb_vorbis_info info = stb_vorbis_get_info(vorbis_);
      rate_ = info.sample_rate;
      channels_ = info.channels;
      frames_ = stb_vorbis_stream_length_in_samples(vorbis_);
      if (channels_ == 0 || channels_ > 2 || rate_ == 0) {
        Close();
        return false;
      }
      return true;
    }

    void Close() {
      if (vorbis_) { stb_vorbis_close(vorbis_); vorbis_ = nullptr; }
      bytes_.clear();
      rate_ = channels_ = 0;
      frames_ = 0;
    }

    uint32_t Read(float* dst, uint32_t frames) override {
      if (!vorbis_ || frames == 0) return 0;
      // stb_vorbis возвращает число сэмплов НА КАНАЛ (не всего float).
      const int got = stb_vorbis_get_samples_float_interleaved(vorbis_,
        static_cast<int>(channels_), dst,
        static_cast<int>(frames * channels_));
      return got > 0 ? static_cast<uint32_t>(got) : 0;
    }

    bool Seek(uint64_t frame) override {
      if (!vorbis_) return false;
      return stb_vorbis_seek_frame(vorbis_,
        static_cast<unsigned int>(frame)) != 0;
    }

    uint32_t sample_rate() const override { return rate_; }
    uint32_t channels() const override { return channels_; }
    uint64_t frame_count() const override { return frames_; }
  };

  /// Декодировать OGG/Vorbis целиком в AudioClip.
  inline bool LoadOgg(const Kernel::String& path, AudioClip& out) {
    OggDecoder dec;
    if (!dec.Open(path)) return false;
    const uint64_t total = dec.frame_count();
    if (total == 0) return false;
    out.sample_rate = dec.sample_rate();
    out.channels = dec.channels();
    out.samples.resize(static_cast<size_t>(total) * out.channels);
    uint64_t done = 0;
    while (done < total) {
      const uint32_t chunk = static_cast<uint32_t>(
        (total - done) > 4096 ? 4096 : (total - done));
      const uint32_t got = dec.Read(out.samples.data() + done * out.channels, chunk);
      if (got == 0) break;
      done += got;
    }
    out.samples.resize(static_cast<size_t>(done) * out.channels);
    return done > 0;
  }

  /// Загрузить звук по расширению (.mp3 → MP3, .flac → FLAC, .ogg/.oga →
  /// OGG, иначе WAV). Диспетчер расширяем: новые форматы добавляются веткой.
  inline bool LoadAudio(const Kernel::String& path, AudioClip& out) {
    const Kernel::String lower = path.to_lower();
    if (lower.find(".mp3") != Kernel::String::npos)
      return LoadMp3(path, out);
    if (lower.find(".flac") != Kernel::String::npos)
      return LoadFlac(path, out);
    if (lower.find(".ogg") != Kernel::String::npos ||
        lower.find(".oga") != Kernel::String::npos)
      return LoadOgg(path, out);
    return LoadWav(path, out);
  }

  /// Открыть стриминговый декодер по расширению (.mp3 → Mp3Decoder,
  /// .flac → FlacDecoder, .ogg/.oga → OggDecoder, иначе WavDecoder).
  /// Владение — у вызывающего (delete).
  inline Decoder* OpenDecoder(const Kernel::String& path) {
    const Kernel::String lower = path.to_lower();
    if (lower.find(".mp3") != Kernel::String::npos) {
      Mp3Decoder* dec = new Mp3Decoder();
      if (dec->Open(path)) return dec;
      delete dec;
      return nullptr;
    }
    if (lower.find(".flac") != Kernel::String::npos) {
      FlacDecoder* dec = new FlacDecoder();
      if (dec->Open(path)) return dec;
      delete dec;
      return nullptr;
    }
    if (lower.find(".ogg") != Kernel::String::npos ||
        lower.find(".oga") != Kernel::String::npos) {
      OggDecoder* dec = new OggDecoder();
      if (dec->Open(path)) return dec;
      delete dec;
      return nullptr;
    }
    WavDecoder* dec = new WavDecoder();
    if (dec->Open(path)) return dec;
    delete dec;
    return nullptr;
  }

} // namespace Rinegine::Sound