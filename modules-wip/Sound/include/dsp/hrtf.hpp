#pragma once
/**
 * @file
 * @brief Параметрический HRTF (бинаурал) без внешних датасетов: модель
 * жёсткой сферы (Woodworth ITD) + однополюсный head-shadow + лёгкий
 * элевационный наклон. Приближение, не измеренная HRTF; внешние датасеты —
 * следующий этап.
 *
 * Вход стерео сводится в моно (позиционный источник — точечный), выход —
 * бинауральное стерео: Межушная разница времени (ITD) дробной задержкой,
 * межушная разница интенсивности (ILD) фильтрацией контралатерального уха.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /**
   * @brief Параметрический HRTF-процессор (стерео-вход → бинауральный стерео).
   *
   * Радиус головы 0.0875 м, скорость звука 343.3 м/с. ITD по Woodworth:
   * r/c*(az + sin az) для передней полусферы; тыл зеркалится вперёд
   * (front/back-неоднозначность — известное ограничение модели).
   */
  struct ParametricHrtf {
    static constexpr float HeadRadius = 0.0875f; ///< м
    static constexpr float SoundSpeed = 343.3f;  ///< м/с

    DelayLine ear_delay[MaxChannels]; ///< линия задержки на ухо
    OnePole shadow[MaxChannels];      ///< head-shadow контралатерального уха
    OnePole elevation[MaxChannels];   ///< элевационный наклон (оба уха)
    float azimuth = 0, elev = 0;      ///< текущее направление
    float rate = 48000.0f;
    bool ready = false;

    /// Выделить линии задержки под частоту rate (запас 1 мс > макс. ITD).
    void Init(float sample_rate) {
      rate = sample_rate;
      const size_t cap = static_cast<size_t>(rate * 0.001f) + 4;
      for (uint32_t c = 0; c < MaxChannels; ++c) {
        ear_delay[c].Init(cap);
        shadow[c].a = 1.0f;
        elevation[c].SetCutoff(rate, 8000.0f);
      }
      ready = true;
    }

    void Reset() {
      for (uint32_t c = 0; c < MaxChannels; ++c) {
        ear_delay[c].Reset();
        shadow[c].Reset();
        elevation[c].Reset();
      }
    }

    /// Установить направление источника (радианы; азимут плюс = справа).
    void SetDirection(float az, float el) {
      azimuth = az;
      elev = el;
      // Элевация: источник выше — чуть ярче (грубый pinna-намёк).
      const float tilt = 6000.0f + 3000.0f * Clamp(__builtin_sinf(elev), -1.0f, 1.0f);
      for (uint32_t c = 0; c < MaxChannels; ++c)
        elevation[c].SetCutoff(rate, tilt);
    }

    /// ITD (с) для азимута: передняя полусфера, тыл зеркалится.
    static float ItdSeconds(float az) {
      float a = az;
      if (a > Pi / 2.0f) a = Pi - a;
      if (a < -Pi / 2.0f) a = -Pi - a;
      return HeadRadius / SoundSpeed * (a + __builtin_sinf(a));
    }

    /// Inplace: стерео-вход сводится в моно и рендерится бинаурально.
    void Process(float* io, uint32_t frames, uint32_t channels) {
      if (!ready) return;
      const float itd = ItdSeconds(azimuth);
      const float delay_samples = (itd < 0 ? -itd : itd) * rate;
      // Источник справа (az>0): правое ухо опережает → левое задерживаем.
      const uint32_t late_ear = azimuth >= 0 ? 0 : 1;
      // Head-shadow per-ear: прямо — оба уха открыты (~6 кГц), сбоку —
      // контралатеральное ухо глухо (~800 Гц). Симметрия при az=0.
      const float side = __builtin_sinf(azimuth);
      for (uint32_t c = 0; c < MaxChannels; ++c) {
        // Левое ухо (c=0) контралатерально при источнике справа (side>0).
        const float amount = Clamp(c == 0 ? side : -side, 0.0f, 1.0f);
        shadow[c].SetCutoff(rate, 800.0f + 5200.0f * (1.0f - amount));
      }
      for (uint32_t i = 0; i < frames; ++i) {
        const float mono = channels >= 2
          ? (io[i * channels] + io[i * channels + 1]) * 0.5f
          : io[i * channels];
        float ears[MaxChannels];
        for (uint32_t c = 0; c < MaxChannels; ++c) {
          ear_delay[c].Write(&mono, 1);
          float v = ear_delay[c].Read(c == late_ear ? delay_samples : 0.0f);
          shadow[c].state[c] += shadow[c].a * (v - shadow[c].state[c]);
          v = shadow[c].state[c];
          elevation[c].state[c] += elevation[c].a * (v - elevation[c].state[c]);
          ears[c] = elevation[c].state[c];
        }
        for (uint32_t c = 0; c < channels && c < MaxChannels; ++c)
          io[i * channels + c] = ears[c];
      }
    }
  };

} // namespace Rinegine::Sound