#pragma once
/**
 * @file
 * @brief MP3 через вендоренный dr_mp3 (public domain / MIT-0, dr_libs):
 * полная загрузка (LoadMp3) и стриминговый Mp3Decoder.
 *
 * dr_mp3 подключён в include/include.hpp: в TU библиотеки — с реализацией
 * (DR_MP3_IMPLEMENTATION), в пользовательских TU — только декларации.
 * Системный ffmpeg не требуется; интерфейс Decoder расширяем (ffmpeg-бэкенд
 * может быть добавлен позже без слома API).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  /**
   * @brief Стриминговый MP3-декодер. Байты файла держатся в памяти
   * (drmp3_init_memory), декодирование — порциями при Read.
   * Не потокобезопасен: вызывать из одного потока (поток микшера).
   */
  class Mp3Decoder : public Decoder {
    Kernel::Array<uint8_t> bytes_;
    drmp3* mp3_ = nullptr;
    uint32_t rate_ = 0, channels_ = 0;
    uint64_t frames_ = 0;

  public:
    Mp3Decoder() = default;
    ~Mp3Decoder() override { Close(); }

    Mp3Decoder(const Mp3Decoder&) = delete;
    Mp3Decoder& operator=(const Mp3Decoder&) = delete;

    /// Открыть файл; false = не MP3/ошибка декодера.
    bool Open(const Kernel::String& path) {
      Close();
      if (!LoadBinaryFile(path, bytes_)) return false;
      mp3_ = new drmp3();
      if (!drmp3_init_memory(mp3_, bytes_.data(), bytes_.size(), nullptr)) {
        delete mp3_; mp3_ = nullptr;
        bytes_.clear();
        return false;
      }
      rate_ = mp3_->sampleRate;
      channels_ = mp3_->channels;
      frames_ = drmp3_get_pcm_frame_count(mp3_);
      if (channels_ == 0 || channels_ > 2 || rate_ == 0) {
        Close();
        return false;
      }
      return true;
    }

    void Close() {
      if (mp3_) { drmp3_uninit(mp3_); delete mp3_; mp3_ = nullptr; }
      bytes_.clear();
      rate_ = channels_ = 0;
      frames_ = 0;
    }

    uint32_t Read(float* dst, uint32_t frames) override {
      if (!mp3_ || frames == 0) return 0;
      // dr_mp3 возвращает число кадров (сэмплов НА КАНАЛ).
      const drmp3_uint64 got = drmp3_read_pcm_frames_f32(mp3_,
        static_cast<drmp3_uint64>(frames), dst);
      return static_cast<uint32_t>(got);
    }

    bool Seek(uint64_t frame) override {
      if (!mp3_) return false;
      return drmp3_seek_to_pcm_frame(mp3_,
        static_cast<drmp3_uint64>(frame)) != 0;
    }

    uint32_t sample_rate() const override { return rate_; }
    uint32_t channels() const override { return channels_; }
    uint64_t frame_count() const override { return frames_; }
  };

  /// Декодировать MP3 целиком в AudioClip.
  inline bool LoadMp3(const Kernel::String& path, AudioClip& out) {
    Mp3Decoder dec;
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

} // namespace Rinegine::Sound