#pragma once
/**
 * @file
 * @brief Компрессор динамики: feed-forward пиковый детектор (связанный
 * стерео — детектор по максимуму каналов, усиление общее, образ не плывёт),
 * жёсткое колено, сглаживание огибающей attack/release, makeup-gain.
 * Без std; коэффициенты через __builtin_expf.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /**
   * @brief Компрессор: выше threshold_db сигнал ослабляется в ratio раз
   * (по превышению в dB). attack/release задают инерцию огибающей (мс).
   */
  struct Compressor {
    float threshold_db = -12.0f; ///< порог (dBFS)
    float ratio = 4.0f;          ///< степень сжатия (>= 1; 1 = без сжатия)
    float makeup_db = 0.0f;      ///< компенсирующее усиление (dB)
    float attack_coef = 0.0f;    ///< коэффициент атаки огибающей
    float release_coef = 0.0f;   ///< коэффициент восстановления
    float env = 0.0f;            ///< пиковая огибающая (линейная)
    bool ready = false;

    /// Инициализация под частоту rate; attack/release в миллисекундах.
    void Init(float rate, float threshold = -12.0f, float ratio_value = 4.0f,
              float attack_ms = 5.0f, float release_ms = 50.0f,
              float makeup = 0.0f) {
      threshold_db = threshold;
      ratio = ratio_value < 1.0f ? 1.0f : ratio_value;
      makeup_db = makeup;
      if (attack_ms < 0.01f) attack_ms = 0.01f;
      if (release_ms < 0.01f) release_ms = 0.01f;
      attack_coef = 1.0f - __builtin_expf(-1.0f / (rate * attack_ms / 1000.0f));
      release_coef = 1.0f - __builtin_expf(-1.0f / (rate * release_ms / 1000.0f));
      env = 0.0f;
      ready = true;
    }

    void Reset() { env = 0.0f; }

    /// Текущее ослабление в dB (<= 0) — для метров/отладки.
    float GainReductionDb() const {
      const float over = GainToDb(env) - threshold_db;
      return over > 0.0f ? -over * (1.0f - 1.0f / ratio) : 0.0f;
    }

    /// Inplace-обработка interleaved-буфера.
    void Process(float* io, uint32_t frames, uint32_t channels) {
      if (!ready) return;
      for (uint32_t i = 0; i < frames; ++i) {
        float peak = 0.0f;
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c) {
          const float v = io[i * channels + c];
          const float a = v < 0 ? -v : v;
          if (a > peak) peak = a;
        }
        const float coef = peak > env ? attack_coef : release_coef;
        env += coef * (peak - env);
        const float gain = DbToGain(GainReductionDb() + makeup_db);
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c)
          io[i * channels + c] *= gain;
      }
    }
  };

} // namespace Rinegine::Sound