#pragma once
/**
 * @file
 * @brief FLAC через вендоренный dr_flac (public domain / MIT-0, dr_libs):
 * полная загрузка (LoadFlac) и стриминговый FlacDecoder.
 *
 * dr_flac подключён в include/include.hpp: в TU библиотеки — с реализацией
 * (DR_FLAC_IMPLEMENTATION), в пользовательских TU — только декларации.
 * Системный ffmpeg не требуется; интерфейс Decoder расширяем (ffmpeg-бэкенд
 * может быть добавлен позже без слома API).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  /**
   * @brief Стриминговый FLAC-декодер. Байты файла держатся в памяти
   * (drflac_open_memory), декодирование — порциями при Read.
   * Не потокобезопасен: вызывать из одного потока (поток микшера).
   */
  class FlacDecoder : public Decoder {
    Kernel::Array<uint8_t> bytes_;
    drflac* flac_ = nullptr;
    uint32_t rate_ = 0, channels_ = 0;
    uint64_t frames_ = 0;

  public:
    FlacDecoder() = default;
    ~FlacDecoder() override { Close(); }

    FlacDecoder(const FlacDecoder&) = delete;
    FlacDecoder& operator=(const FlacDecoder&) = delete;

    /// Открыть файл; false = не FLAC/ошибка декодера.
    bool Open(const Kernel::String& path) {
      Close();
      if (!LoadBinaryFile(path, bytes_)) return false;
      flac_ = drflac_open_memory(bytes_.data(), bytes_.size(), nullptr);
      if (!flac_) { bytes_.clear(); return false; }
      rate_ = flac_->sampleRate;
      channels_ = flac_->channels;
      frames_ = flac_->totalPCMFrameCount;
      if (channels_ == 0 || channels_ > 2 || rate_ == 0) {
        Close();
        return false;
      }
      return true;
    }

    void Close() {
      if (flac_) { drflac_close(flac_); flac_ = nullptr; }
      bytes_.clear();
      rate_ = channels_ = 0;
      frames_ = 0;
    }

    uint32_t Read(float* dst, uint32_t frames) override {
      if (!flac_ || frames == 0) return 0;
      // dr_flac возвращает число кадров (сэмплов НА КАНАЛ).
      const drflac_uint64 got = drflac_read_pcm_frames_f32(flac_,
        static_cast<drflac_uint64>(frames), dst);
      return static_cast<uint32_t>(got);
    }

    bool Seek(uint64_t frame) override {
      if (!flac_) return false;
      return drflac_seek_to_pcm_frame(flac_,
        static_cast<drflac_uint64>(frame)) != 0;
    }

    uint32_t sample_rate() const override { return rate_; }
    uint32_t channels() const override { return channels_; }
    uint64_t frame_count() const override { return frames_; }
  };

  /// Декодировать FLAC целиком в AudioClip.
  inline bool LoadFlac(const Kernel::String& path, AudioClip& out) {
    FlacDecoder dec;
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