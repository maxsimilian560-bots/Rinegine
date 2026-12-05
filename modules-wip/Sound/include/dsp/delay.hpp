#pragma once
/**
 * @file
 * @brief Задержки: Echo (обратная связь, «эхо») и Chorus (модулируемая
 * задержка с LFO). На базе DelayLine (дробное чтение), без std.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /**
   * @brief Эхо: линия задержки с обратной связью и балансом wet/dry.
   * Первое эхо появляется через delay_ms, каждое следующее тише на
   * feedback. Стабильно при feedback < 1 (ограничен 0.95).
   */
  struct Echo {
    DelayLine delay[MaxChannels];
    float feedback = 0.35f; ///< 0..0.95 — затухание повторов
    float wet = 0.3f;       ///< доля эха
    float dry = 0.7f;       ///< доля исходного сигнала
    float delay_samples = 1;
    bool ready = false;

    /// Инициализация под частоту rate; задержка в миллисекундах.
    void Init(float rate, float delay_ms, float fb = 0.35f,
              float wet_level = 0.3f, float dry_level = 0.7f) {
      delay_samples = rate * delay_ms / 1000.0f;
      if (delay_samples < 1) delay_samples = 1;
      for (uint32_t c = 0; c < MaxChannels; ++c)
        delay[c].Init(static_cast<size_t>(delay_samples) + 2);
      feedback = Clamp(fb, 0.0f, 0.95f);
      wet = wet_level; dry = dry_level;
      ready = true;
    }

    void Reset() {
      for (uint32_t c = 0; c < MaxChannels; ++c) delay[c].Reset();
    }

    /// Inplace-обработка interleaved-буфера.
    void Process(float* io, uint32_t frames, uint32_t channels) {
      if (!ready) return;
      for (uint32_t i = 0; i < frames; ++i) {
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c) {
          const float input = io[i * channels + c];
          const float out = delay[c].Read(delay_samples - 1);
          const float in = input + out * feedback;
          delay[c].Write(&in, 1);
          io[i * channels + c] = dry * input + wet * out;
        }
      }
    }
  };

  /**
   * @brief Хорус: задержка, модулируемая синусоидальным LFO (на канал —
   * свой, правый со сдвигом фазы 90° для стерео-ширины). Смешивает
   * модулированную копию с исходным сигналом.
   */
  struct Chorus {
    DelayLine delay[MaxChannels];
    float base_samples = 1;  ///< центральная задержка (сэмплы)
    float depth_samples = 0; ///< амплитуда модуляции (сэмплы)
    float lfo_step = 0;      ///< приращение фазы LFO за сэмпл (циклы)
    float phase[MaxChannels] = { 0, 0.25f };
    float wet = 0.5f, dry = 0.5f;
    bool ready = false;

    /**
     * @brief Инициализация под частоту rate.
     * @param base_ms центральная задержка (мс)
     * @param depth_ms амплитуда модуляции (мс)
     * @param lfo_hz частота LFO (Гц)
     */
    void Init(float rate, float base_ms = 15.0f, float depth_ms = 3.0f,
              float lfo_hz = 0.8f, float wet_level = 0.5f, float dry_level = 0.5f) {
      if (base_ms < 1.0f) base_ms = 1.0f;
      if (depth_ms < 0.0f) depth_ms = 0.0f;
      base_samples = base_ms * rate / 1000.0f;
      depth_samples = depth_ms * rate / 1000.0f;
      lfo_step = Clamp(lfo_hz, 0.0f, 20.0f) / rate;
      const size_t cap = static_cast<size_t>(base_samples + depth_samples) + 4;
      for (uint32_t c = 0; c < MaxChannels; ++c) delay[c].Init(cap);
      phase[0] = 0; phase[1] = 0.25f;
      wet = wet_level; dry = dry_level;
      ready = true;
    }

    void Reset() {
      for (uint32_t c = 0; c < MaxChannels; ++c) delay[c].Reset();
      phase[0] = 0; phase[1] = 0.25f;
    }

    /// Inplace-обработка interleaved-буфера.
    void Process(float* io, uint32_t frames, uint32_t channels) {
      if (!ready) return;
      for (uint32_t i = 0; i < frames; ++i) {
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c) {
          const float input = io[i * channels + c];
          delay[c].Write(&input, 1);
          const float lfo = __builtin_sinf(2.0f * Pi * phase[c]);
          float d = base_samples + depth_samples * lfo;
          if (d < 1.0f) d = 1.0f;
          const float out = delay[c].Read(d);
          io[i * channels + c] = dry * input + wet * out;
          phase[c] += lfo_step;
          if (phase[c] >= 1.0f) phase[c] -= 1.0f;
        }
      }
    }
  };

} // namespace Rinegine::Sound