#pragma once
/**
 * @file
 * @brief WAV/RIFF: парсер (PCM 8/16/24/32, IEEE float32/64,
 * WAVE_FORMAT_EXTENSIBLE) + стриминговый WavDecoder. Конвертация в
 * interleaved float при чтении.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  namespace detail {

    /// Чтение u16/u32 little-endian из байтов.
    inline uint16_t WavU16(const uint8_t* p) {
      return static_cast<uint16_t>(p[0] | (p[1] << 8));
    }
    inline uint32_t WavU32(const uint8_t* p) {
      return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8)
           | (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
    }

    /// Разобранный fmt-чанк.
    struct WavFormat {
      uint16_t format = 0;      ///< 1 = PCM, 3 = IEEE float, 0xFFFE = extensible
      uint16_t channels = 0;
      uint32_t rate = 0;
      uint16_t bits = 0;        ///< бит на сэмпл
      uint16_t block_align = 0; ///< байт на кадр
    };

    /// Найти чанки fmt/data; вернуть false при повреждённом RIFF.
    inline bool WavParseChunks(const uint8_t* data, size_t size,
                               WavFormat& fmt, size_t& data_off, size_t& data_size) {
      if (size < 44) return false;
      if (__builtin_memcmp(data, "RIFF", 4) != 0 ||
          __builtin_memcmp(data + 8, "WAVE", 4) != 0) return false;
      bool have_fmt = false, have_data = false;
      size_t off = 12;
      while (off + 8 <= size) {
        const uint32_t chunk_size = WavU32(data + off + 4);
        const size_t body = off + 8;
        if (body + chunk_size > size) return false;
        if (__builtin_memcmp(data + off, "fmt ", 4) == 0 && chunk_size >= 16) {
          fmt.format = WavU16(data + body);
          fmt.channels = WavU16(data + body + 2);
          fmt.rate = WavU32(data + body + 4);
          fmt.block_align = WavU16(data + body + 12);
          fmt.bits = WavU16(data + body + 14);
          if (fmt.format == 0xFFFE && chunk_size >= 40) {
            // Extensible: SubFormat GUID, первые 2 байта — код формата.
            fmt.format = WavU16(data + body + 24);
          }
          have_fmt = true;
        }
        else if (__builtin_memcmp(data + off, "data", 4) == 0) {
          data_off = body;
          data_size = chunk_size;
          have_data = true;
        }
        off = body + chunk_size + (chunk_size & 1); // чанки выровнены на 2
      }
      if (!have_fmt || !have_data) return false;
      if (fmt.channels == 0 || fmt.channels > 2 || fmt.rate == 0) return false;
      if (fmt.block_align == 0)
        fmt.block_align = static_cast<uint16_t>(fmt.channels * (fmt.bits / 8));
      return fmt.format == 1 || fmt.format == 3;
    }

    /// Конвертировать кадры WAV в interleaved float (mono остаётся mono).
    inline void WavConvert(const uint8_t* src, float* dst, uint32_t frames,
                           const WavFormat& fmt) {
      const size_t samples = static_cast<size_t>(frames) * fmt.channels;
      if (fmt.format == 3) {
        if (fmt.bits == 32) {
          __builtin_memcpy(dst, src, samples * sizeof(float));
        }
        else if (fmt.bits == 64) {
          for (size_t i = 0; i < samples; ++i) {
            double d;
            __builtin_memcpy(&d, src + i * 8, sizeof(d));
            dst[i] = static_cast<float>(d);
          }
        }
        return;
      }
      switch (fmt.bits) {
        case 8:  U8ToFloat(src, dst, samples); break;
        case 16: S16ToFloat(reinterpret_cast<const int16_t*>(src), dst, samples); break;
        case 24: S24ToFloat(src, dst, samples); break;
        case 32: S32ToFloat(reinterpret_cast<const int32_t*>(src), dst, samples); break;
        default: break;
      }
    }

  } // namespace detail

  /// Разобрать WAV из памяти в AudioClip (interleaved float).
  inline bool ParseWav(const uint8_t* data, size_t size, AudioClip& out) {
    detail::WavFormat fmt;
    size_t data_off = 0, data_size = 0;
    if (!detail::WavParseChunks(data, size, fmt, data_off, data_size)) return false;
    const uint32_t frames = static_cast<uint32_t>(data_size / fmt.block_align);
    out.sample_rate = fmt.rate;
    out.channels = fmt.channels;
    out.samples.resize(static_cast<size_t>(frames) * fmt.channels);
    detail::WavConvert(data + data_off, out.samples.data(), frames, fmt);
    return true;
  }

  /// Загрузить WAV-файл целиком.
  inline bool LoadWav(const Kernel::String& path, AudioClip& out) {
    Kernel::Array<uint8_t> bytes;
    if (!LoadBinaryFile(path, bytes)) return false;
    return ParseWav(bytes.data(), bytes.size(), out);
  }

  /**
   * @brief Стриминговый WAV-декодер: держит байты файла, конвертирует
   * порции при Read. Seek — по кадрам.
   */
  class WavDecoder : public Decoder {
    Kernel::Array<uint8_t> bytes_;
    detail::WavFormat fmt_;
    size_t data_off_ = 0, data_size_ = 0;
    size_t cursor_ = 0; ///< байтовая позиция внутри data

  public:
    /// Открыть файл; false = не WAV/ошибка.
    bool Open(const Kernel::String& path) {
      if (!LoadBinaryFile(path, bytes_)) return false;
      if (!detail::WavParseChunks(bytes_.data(), bytes_.size(), fmt_,
                                  data_off_, data_size_)) {
        bytes_.clear();
        return false;
      }
      cursor_ = 0;
      return true;
    }

    uint32_t Read(float* dst, uint32_t frames) override {
      const size_t remain = data_size_ - cursor_;
      uint32_t avail = static_cast<uint32_t>(remain / fmt_.block_align);
      if (frames < avail) avail = frames;
      if (avail == 0) return 0;
      detail::WavConvert(bytes_.data() + data_off_ + cursor_, dst, avail, fmt_);
      cursor_ += static_cast<size_t>(avail) * fmt_.block_align;
      return avail;
    }

    bool Seek(uint64_t frame) override {
      const uint64_t total = frame_count();
      if (frame > total) return false;
      cursor_ = static_cast<size_t>(frame) * fmt_.block_align;
      return true;
    }

    uint32_t sample_rate() const override { return fmt_.rate; }
    uint32_t channels() const override { return fmt_.channels; }
    uint64_t frame_count() const override {
      return fmt_.block_align ? data_size_ / fmt_.block_align : 0;
    }
  };

} // namespace Rinegine::Sound