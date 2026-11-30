#pragma once
/**
 * @file
 * @brief Реверберация Шрёдера: 4 гребенчатых фильтра (comb) с демпфированием
 * + 2 всенаправляющих (all-pass) на канал, лёгкий стерео-разброс задержек.
 *
 * Без внешних данных и FFT; стабильна при room_size < 1. Используется как
 * эффект на мастер-шине (посыл) или на источнике.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /**
   * @brief Comb-фильтр с однополюсным демпфированием в петле обратной связи.
   */
  struct CombFilter {
    DelayLine delay;
    OnePole damp;
    float feedback = 0.84f; ///< room_size (0..1)
    float delay_samples = 1; ///< длина петли D (Read(D-1) = задержка D)

    void Init(float rate, float delay_ms, float room_size, float damping) {
      delay_samples = rate * delay_ms / 1000.0f;
      if (delay_samples < 1) delay_samples = 1;
      delay.Init(static_cast<size_t>(delay_samples) + 2);
      damp.SetCutoff(rate, Lerp(20000.0f, 200.0f, Clamp(damping, 0.0f, 1.0f)));
      feedback = Clamp(room_size, 0.0f, 0.98f);
    }

    void Reset() { delay.Reset(); damp.Reset(); }

    /// Обработать один канал: вернуть wet-сэмпл, вход не менять.
    float ProcessSample(float input, uint32_t channel) {
      const float out = delay.Read(delay_samples - 1);
      // Демпфируем состояние фильтра, затем пишем вход + обратную связь.
      float fb = out;
      damp.state[channel] += damp.a * (fb - damp.state[channel]);
      fb = damp.state[channel];
      float in = input + fb * feedback;
      delay.Write(&in, 1);
      return out;
    }
  };

  /**
   * @brief All-pass фильтр (рассеивание эхо).
   */
  struct AllPassFilter {
    DelayLine delay;
    float feedback = 0.5f;
    float delay_samples = 1; ///< длина петли D (Read(D-1) = задержка D)

    void Init(float rate, float delay_ms) {
      delay_samples = rate * delay_ms / 1000.0f;
      if (delay_samples < 1) delay_samples = 1;
      delay.Init(static_cast<size_t>(delay_samples) + 2);
    }

    void Reset() { delay.Reset(); }

    float ProcessSample(float input) {
      const float delayed = delay.Read(delay_samples - 1);
      const float in = input + delayed * feedback;
      delay.Write(&in, 1);
      return delayed - in * feedback;
    }
  };

  /**
   * @brief Стерео-реверб Шрёдера (4 comb + 2 all-pass на канал).
   *
   * Параметры по умолчанию дают небольшую комнату; wet/dry задают баланс.
   * Обработка inplace: io = dry*io + wet*reverb(io).
   */
  struct SchroederReverb {
    static constexpr uint32_t CombCount = 4;
    static constexpr uint32_t AllPassCount = 2;

    CombFilter combs[MaxChannels][CombCount];
    AllPassFilter allpasses[MaxChannels][AllPassCount];
    float wet = 0.3f, dry = 0.7f;
    bool ready = false;

    /// Базовые задержки comb (мс) — взаимно простые, без металлических призвуков.
    static constexpr float CombMs[CombCount] = { 29.7f, 37.1f, 41.1f, 43.7f };
    /// Задержки all-pass (мс).
    static constexpr float AllPassMs[AllPassCount] = { 5.0f, 1.7f };
    /// Стерео-разброс (мс): правый канал чуть длиннее.
    static constexpr float StereoSpreadMs = 0.9f;

    /**
     * @brief Инициализация под частоту rate.
     * @param rate частота дискретизации (Гц)
     * @param room_size 0..1 — длина хвоста
     * @param damping 0..1 — глухость
     * @param wet_level доля обработанного сигнала
     * @param dry_level доля исходного сигнала
     */
    void Init(float rate, float room_size = 0.84f, float damping = 0.2f,
              float wet_level = 0.3f, float dry_level = 0.7f) {
      for (uint32_t c = 0; c < MaxChannels; ++c) {
        const float spread = c == 1 ? StereoSpreadMs : 0.0f;
        for (uint32_t i = 0; i < CombCount; ++i)
          combs[c][i].Init(rate, CombMs[i] + spread, room_size, damping);
        for (uint32_t i = 0; i < AllPassCount; ++i)
          allpasses[c][i].Init(rate, AllPassMs[i] + spread);
      }
      wet = wet_level; dry = dry_level;
      ready = true;
    }

    void Reset() {
      for (uint32_t c = 0; c < MaxChannels; ++c) {
        for (uint32_t i = 0; i < CombCount; ++i) combs[c][i].Reset();
        for (uint32_t i = 0; i < AllPassCount; ++i) allpasses[c][i].Reset();
      }
    }

    /// Inplace-обработка interleaved-буфера.
    void Process(float* io, uint32_t frames, uint32_t channels) {
      if (!ready) return;
      for (uint32_t i = 0; i < frames; ++i) {
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c) {
          const float input = io[i * channels + c];
          float acc = 0;
          for (uint32_t k = 0; k < CombCount; ++k)
            acc += combs[c][k].ProcessSample(input, c);
          for (uint32_t k = 0; k < AllPassCount; ++k)
            acc = allpasses[c][k].ProcessSample(acc);
          io[i * channels + c] = dry * input + wet * acc * 0.25f;
        }
      }
    }
  };

} // namespace Rinegine::Sound