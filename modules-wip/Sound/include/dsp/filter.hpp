#pragma once
/**
 * @file
 * @brief DSP-фильтры: биквад (low-pass/high-pass), однополюсный фильтр,
 * линия задержки с дробным чтением. Состояние — на 2 канала (стерео).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /// Максимум каналов микшера/эффектов (стерео).
  constexpr uint32_t MaxChannels = 2;

  /**
   * @brief Биквад-фильтр (RBJ cookbook), Direct Form I.
   * Один экземпляр обрабатывает до 2 каналов с раздельным состоянием.
   */
  struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; ///< коэффициенты (a0 = 1)
    float x1[MaxChannels] = { 0, 0 }, x2[MaxChannels] = { 0, 0 };
    float y1[MaxChannels] = { 0, 0 }, y2[MaxChannels] = { 0, 0 };

    /// Low-pass: срез cutoff (Гц), добротность q (0.707 = Баттерворт).
    static Biquad LowPass(float rate, float cutoff, float q = 0.70710678f) {
      Biquad f;
      cutoff = Clamp(cutoff, 1.0f, rate * 0.49f);
      const float w0 = 2.0f * Pi * cutoff / rate;
      const float cw = __builtin_cosf(w0), sw = __builtin_sinf(w0);
      const float alpha = sw / (2.0f * q);
      const float a0 = 1.0f + alpha;
      f.b0 = ((1.0f - cw) / 2.0f) / a0;
      f.b1 = (1.0f - cw) / a0;
      f.b2 = f.b0;
      f.a1 = (-2.0f * cw) / a0;
      f.a2 = (1.0f - alpha) / a0;
      return f;
    }

    /// High-pass: срез cutoff (Гц).
    static Biquad HighPass(float rate, float cutoff, float q = 0.70710678f) {
      Biquad f;
      cutoff = Clamp(cutoff, 1.0f, rate * 0.49f);
      const float w0 = 2.0f * Pi * cutoff / rate;
      const float cw = __builtin_cosf(w0), sw = __builtin_sinf(w0);
      const float alpha = sw / (2.0f * q);
      const float a0 = 1.0f + alpha;
      f.b0 = ((1.0f + cw) / 2.0f) / a0;
      f.b1 = (-(1.0f + cw)) / a0;
      f.b2 = f.b0;
      f.a1 = (-2.0f * cw) / a0;
      f.a2 = (1.0f - alpha) / a0;
      return f;
    }

    /// Сброс состояния.
    void Reset() {
      for (uint32_t c = 0; c < MaxChannels; ++c)
        x1[c] = x2[c] = y1[c] = y2[c] = 0;
    }

    /// Обработка interleaved-буфера (frames кадров, channels каналов).
    void Process(float* io, uint32_t frames, uint32_t channels) {
      for (uint32_t i = 0; i < frames; ++i) {
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c) {
          const float x = io[i * channels + c];
          const float y = b0 * x + b1 * x1[c] + b2 * x2[c]
                        - a1 * y1[c] - a2 * y2[c];
          x2[c] = x1[c]; x1[c] = x;
          y2[c] = y1[c]; y1[c] = y;
          io[i * channels + c] = y;
        }
      }
    }
  };

  /**
   * @brief Однополюсный low-pass: y += a*(x - y). Дёшев, для демпфирования
   * реверба и head-shadow HRTF.
   */
  struct OnePole {
    float a = 1.0f; ///< коэффициент сглаживания (0..1]
    float state[MaxChannels] = { 0, 0 };

    /// Настроить срез (Гц) для частоты дискретизации rate.
    void SetCutoff(float rate, float cutoff) {
      cutoff = Clamp(cutoff, 1.0f, rate * 0.49f);
      a = Clamp(2.0f * Pi * cutoff / rate, 0.0f, 1.0f);
    }

    void Reset() { state[0] = state[1] = 0; }

    void Process(float* io, uint32_t frames, uint32_t channels) {
      for (uint32_t i = 0; i < frames; ++i)
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c) {
          state[c] += a * (io[i * channels + c] - state[c]);
          io[i * channels + c] = state[c];
        }
    }
  };

  /**
   * @brief Кольцевая линия задержки с дробным (linear-interp) чтением.
   * Один экземпляр — один канал; для стерео создают два.
   */
  struct DelayLine {
    Kernel::Array<float> buffer; ///< кольцо
    size_t pos = 0;              ///< позиция записи

    /// Выделить задержку до max_samples (в сэмплах).
    void Init(size_t max_samples) {
      buffer.resize(max_samples + 1);
      for (size_t i = 0; i < buffer.size(); ++i) buffer[i] = 0;
      pos = 0;
    }

    void Reset() {
      for (size_t i = 0; i < buffer.size(); ++i) buffer[i] = 0;
      pos = 0;
    }

    /// Записать сэмплы (продвигает позицию).
    void Write(const float* src, uint32_t samples) {
      const size_t n = buffer.size();
      if (n == 0) return;
      for (uint32_t i = 0; i < samples; ++i) {
        buffer[pos] = src[i];
        pos = (pos + 1) % n;
      }
    }

    /// Прочитать сэмплы без продвижения (текущий кадр = задержка 0).
    float Read(float delay_samples) const {
      const size_t n = buffer.size();
      if (n == 0) return 0;
      if (delay_samples < 0) delay_samples = 0;
      if (delay_samples > static_cast<float>(n - 1))
        delay_samples = static_cast<float>(n - 1);
      const size_t i0 = static_cast<size_t>(delay_samples);
      const float frac = delay_samples - static_cast<float>(i0);
      // pos указывает на следующую запись; задержка d читает pos-1-d.
      const size_t a = (pos + n - 1 - i0) % n;
      const size_t b = (a + n - 1) % n;
      return Lerp(buffer[a], buffer[b], frac);
    }
  };

} // namespace Rinegine::Sound