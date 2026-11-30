/**
 * @file
 * @brief Общие хелперы примеров Sound: процедурные клипы, запись WAV,
 * RMS/Гёрцель, разбор аргументов. Без внешних ассетов и без std.
 *
 * Используется music_player.cpp, spatial_audio.cpp, pro_sound.cpp.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 */
#pragma once

#include <time.h>
// Sound сам подключает WIP-ядро (цепочка include.hpp).
#include <Rinegine/WIP/Sound>

namespace sound_common {

  namespace K = Rinegine::Kernel;
  namespace S = Rinegine::Sound;

  /// Синус-клип (interleaved float, channels 1 или 2).
  inline S::AudioClip MakeSine(uint32_t rate, float freq, uint32_t frames,
                               float amp, uint32_t channels = 1) {
    S::AudioClip c;
    c.sample_rate = rate;
    c.channels = channels;
    c.samples.resize(static_cast<size_t>(frames) * channels);
    for (uint32_t i = 0; i < frames; ++i) {
      const float s = amp * __builtin_sinf(2.0f * S::Pi * freq * i / rate);
      for (uint32_t ch = 0; ch < channels; ++ch)
        c.samples[i * channels + ch] = s;
    }
    return c;
  }

  /// Аддитивный клип (сумма гармоник) — для pro_sound.
  inline S::AudioClip MakeAdditive(uint32_t rate, float base, uint32_t frames,
                                   float amp, uint32_t harmonics = 4) {
    S::AudioClip c;
    c.sample_rate = rate;
    c.channels = 1;
    c.samples.resize(frames);
    for (uint32_t i = 0; i < frames; ++i) {
      float s = 0;
      for (uint32_t h = 1; h <= harmonics; ++h)
        s += __builtin_sinf(2.0f * S::Pi * base * h * i / rate) / h;
      c.samples[i] = amp * s;
    }
    return c;
  }

  /// Записать s16 WAV (mono или stereo) из клипа.
  inline bool WriteWav(const K::String& path, const S::AudioClip& clip) {
    const size_t n = clip.samples.size();      // всего сэмплов (interleaved)
    const size_t data_size = n * 2;
    const size_t total = 44 + data_size;
    const uint16_t ch = static_cast<uint16_t>(clip.channels);
    K::Array<uint8_t> b;
    b.resize(total);
    auto put32 = [&](size_t off, uint32_t v) {
      for (int i = 0; i < 4; ++i) b[off + i] = static_cast<uint8_t>(v >> (8 * i));
    };
    auto put16 = [&](size_t off, uint16_t v) {
      b[off] = static_cast<uint8_t>(v & 0xFF);
      b[off + 1] = static_cast<uint8_t>(v >> 8);
    };
    __builtin_memcpy(b.data(), "RIFF", 4);
    put32(4, static_cast<uint32_t>(total - 8));
    __builtin_memcpy(b.data() + 8, "WAVEfmt ", 8);
    put32(16, 16);
    put16(20, 1);                       // PCM
    put16(22, ch);
    put32(24, clip.sample_rate);
    put32(28, clip.sample_rate * ch * 2);
    put16(32, static_cast<uint16_t>(ch * 2));
    put16(34, 16);
    __builtin_memcpy(b.data() + 36, "data", 4);
    put32(40, static_cast<uint32_t>(data_size));
    K::Array<int16_t> s16;
    s16.resize(n);
    S::FloatToS16(clip.samples.data(), s16.data(), n);
    __builtin_memcpy(b.data() + 44, s16.data(), data_size);

    K::Stream s = K::File::open(path.c_str(),
      K::File::FLAG::WRITE | K::File::FLAG::CREATE |
      K::File::FLAG::TRUNC | K::File::FLAG::BINARY);
    if (K::Flags::has(s.flags, K::STREAM_ERROR)) return false;
    K::StreamResult r = K::File::write_raw(s.handle, b.data(), b.size());
    K::File::close(s.handle);
    return r.ok() && r.bytes == b.size();
  }

  /// RMS канала (interleaved stereo).
  inline float Rms(const float* buf, uint32_t frames, uint32_t ch) {
    if (frames == 0) return 0;
    double acc = 0;
    for (uint32_t i = 0; i < frames; ++i) {
      const float v = buf[i * 2 + ch];
      acc += v * v;
    }
    return static_cast<float>(__builtin_sqrt(acc / frames));
  }

  /// Энергия Гёрцеля на частоте freq в канале ch.
  inline float Goertzel(const float* buf, uint32_t frames, uint32_t ch,
                        float freq, float rate) {
    const float w = 2.0f * S::Pi * freq / rate;
    const float coeff = 2.0f * __builtin_cosf(w);
    float s1 = 0, s2 = 0;
    for (uint32_t i = 0; i < frames; ++i) {
      const float s0 = buf[i * 2 + ch] + coeff * s1 - s2;
      s2 = s1; s1 = s0;
    }
    return __builtin_sqrtf(s1 * s1 + s2 * s2 - coeff * s1 * s2) / frames;
  }

  /// Общие аргументы примеров: --periods=N --check --device=NAME.
  struct Args {
    long periods = 200;
    bool check = false;
    K::String device;
  };

  inline Args ParseArgs() {
    Args a;
    for (size_t i = 1; i < K::Main::Arguments.size(); ++i) {
      const K::String& s = K::Main::Arguments[i];
      if (s.starts_with("--periods=")) {
        long n = 0;
        for (size_t c = 10; c < s.size(); ++c) {
          if (s[c] < '0' || s[c] > '9') break;
          n = n * 10 + (s[c] - '0');
        }
        a.periods = n;
      }
      else if (s == "--check") a.check = true;
      else if (s.starts_with("--device=")) a.device = s.substr(9);
    }
    return a;
  }

  /// Пауза на один период (для device-режима).
  inline void WaitPeriod(uint32_t period, uint32_t rate) {
    const long ns = static_cast<long>(1000000000LL * period / rate);
    struct timespec ts = { ns / 1000000000L, ns % 1000000000L };
    nanosleep(&ts, nullptr);
  }

} // namespace sound_common