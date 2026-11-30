#pragma once
/**
 * @file
 * @brief Форматы звука: AudioClip (декодированные данные), Decoder
 * (стриминг), конвертеры сэмплов. Внутренний формат модуля — interleaved
 * float32; конвертация s16/u8/s24/s32/float и mono/stereo выполняется при
 * загрузке и в микшере (realtime).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

namespace Rinegine::Sound {

  /**
   * @brief Декодированный звук в памяти: interleaved float [-1, 1].
   * Загружается LoadWav/LoadOgg/LoadAudio или заполняется вручную.
   */
  struct AudioClip {
    Kernel::Array<float> samples; ///< interleaved float
    uint32_t sample_rate = 0;     ///< частота дискретизации
    uint32_t channels = 0;        ///< каналов (1 или 2)

    /// Кадров (сэмплов на канал).
    uint64_t FrameCount() const {
      return channels ? samples.size() / channels : 0;
    }
  };

  /**
   * @brief Стриминговый декодер (Music/ProSound): последовательное чтение
   * interleaved float. Вызывается из потока микшера; Seek — оттуда же.
   */
  class Decoder {
  public:
    virtual ~Decoder() = default;

    /// Прочитать до frames кадров; вернуть фактически прочитанные (0 = EOF).
    virtual uint32_t Read(float* dst, uint32_t frames) = 0;

    /// Перемотать на кадр (для лупа). false = не поддерживается/ошибка.
    virtual bool Seek(uint64_t frame) = 0;

    virtual uint32_t sample_rate() const = 0;
    virtual uint32_t channels() const = 0;
    /// Полная длина в кадрах (0 = неизвестна).
    virtual uint64_t frame_count() const = 0;
  };

  // --- Конвертеры сэмплов (realtime-совместимые, без аллокаций) ---

  /// s16 LE → float.
  inline void S16ToFloat(const int16_t* src, float* dst, size_t samples) {
    for (size_t i = 0; i < samples; ++i)
      dst[i] = static_cast<float>(src[i]) * (1.0f / 32768.0f);
  }

  /// float → s16 LE (с ограничением).
  inline void FloatToS16(const float* src, int16_t* dst, size_t samples) {
    for (size_t i = 0; i < samples; ++i) {
      const float v = Clamp(src[i], -1.0f, 1.0f);
      dst[i] = static_cast<int16_t>(v * 32767.0f);
    }
  }

  /// u8 (0..255, центр 128) → float.
  inline void U8ToFloat(const uint8_t* src, float* dst, size_t samples) {
    for (size_t i = 0; i < samples; ++i)
      dst[i] = (static_cast<float>(src[i]) - 128.0f) * (1.0f / 128.0f);
  }

  /// s24 LE (3 байта) → float.
  inline void S24ToFloat(const uint8_t* src, float* dst, size_t samples) {
    for (size_t i = 0; i < samples; ++i) {
      int32_t v = static_cast<int32_t>(src[i * 3])
                | (static_cast<int32_t>(src[i * 3 + 1]) << 8)
                | (static_cast<int32_t>(src[i * 3 + 2]) << 16);
      if (v & 0x800000) v |= static_cast<int32_t>(0xFF000000u); // знаковое расширение
      dst[i] = static_cast<float>(v) * (1.0f / 8388608.0f);
    }
  }

  /// s32 LE → float.
  inline void S32ToFloat(const int32_t* src, float* dst, size_t samples) {
    for (size_t i = 0; i < samples; ++i)
      dst[i] = static_cast<float>(static_cast<double>(src[i]) * (1.0 / 2147483648.0));
  }

  /// mono → stereo (дублирование).
  inline void MonoToStereo(const float* src, float* dst, uint32_t frames) {
    for (uint32_t i = 0; i < frames; ++i) {
      dst[i * 2] = src[i];
      dst[i * 2 + 1] = src[i];
    }
  }

  /// stereo → mono (среднее).
  inline void StereoToMono(const float* src, float* dst, uint32_t frames) {
    for (uint32_t i = 0; i < frames; ++i)
      dst[i] = (src[i * 2] + src[i * 2 + 1]) * 0.5f;
  }

  /**
   * @brief Бинарная загрузка файла (Kernel::File, без текст-режима —
   * WAV/OGG содержат нулевые байты). false = файл не открыт/ошибка чтения.
   */
  inline bool LoadBinaryFile(const Kernel::String& path,
                             Kernel::Array<uint8_t>& out) {
    Kernel::Stream s = Kernel::File::open(path.c_str(),
      Kernel::File::FLAG::READ | Kernel::File::FLAG::BINARY);
    if (Kernel::Flags::has(s.flags, Kernel::STREAM_ERROR)) return false;
    const int64_t sz = Kernel::File::size(s.handle);
    if (sz <= 0) { Kernel::File::close(s.handle); return false; }
    out.resize(static_cast<size_t>(sz));
    size_t done = 0;
    while (done < out.size()) {
      Kernel::StreamResult r = Kernel::File::read_raw(s.handle,
        out.data() + done, out.size() - done);
      if (!r.ok() || r.bytes == 0) break;
      done += r.bytes;
    }
    Kernel::File::close(s.handle);
    if (done != out.size()) { out.clear(); return false; }
    return true;
  }

  // --- Загрузка (реализации: wav.hpp / vorbis.hpp) ---

  /// Разобрать WAV из памяти (PCM 8/16/24/32, float32/64, extensible).
  bool ParseWav(const uint8_t* data, size_t size, AudioClip& out);

  /// Загрузить WAV-файл целиком.
  bool LoadWav(const Kernel::String& path, AudioClip& out);

  /// Декодировать OGG/Vorbis целиком (stb_vorbis).
  bool LoadOgg(const Kernel::String& path, AudioClip& out);

  /// Загрузить звук по расширению (.wav/.ogg); иначе — WAV-проба.
  bool LoadAudio(const Kernel::String& path, AudioClip& out);

  /// Открыть стриминговый декодер по расширению (.ogg → OggDecoder,
  /// иначе WavDecoder). Владение — у вызывающего (delete).
  Decoder* OpenDecoder(const Kernel::String& path);

} // namespace Rinegine::Sound