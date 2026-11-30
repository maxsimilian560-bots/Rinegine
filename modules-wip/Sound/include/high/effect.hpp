#pragma once
/**
 * @file
 * @brief Конкретные эффекты звука (цепочки над сущностями и мастер-шиной):
 * Gain, Panner (equal-power), LowPass (окклюзия), Reverb (Шрёдер),
 * Hrtf (параметрический бинаурал). База — dsp/effect.hpp.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Громкость (линейный коэффициент).
  class GainEffect : public Effect {
  public:
    float gain = 1;
    explicit GainEffect(float g = 1) : gain(g) {}
    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t) override {
      for (size_t i = 0; i < static_cast<size_t>(frames) * channels; ++i)
        io[i] *= gain;
    }
  };

  /**
   * @brief Панорама equal-power по азимуту (L^2+R^2=1).
   * Для не-HRTF позиционирования; scale домножает оба канала.
   */
  class PannerEffect : public Effect {
  public:
    float left = 0.70710678f, right = 0.70710678f;
    float scale = 1;

    /// Азимут (радианы, 0 = прямо, плюс = справа).
    void SetAzimuth(float azimuth) { EqualPowerPan(azimuth, left, right); }

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t) override {
      if (channels < 2) {
        for (uint32_t i = 0; i < frames; ++i) io[i] *= (left + right) * 0.5f * scale;
        return;
      }
      for (uint32_t i = 0; i < frames; ++i) {
        io[i * 2] *= left * scale;
        io[i * 2 + 1] *= right * scale;
      }
    }
  };

  /**
   * @brief Low-pass (биквад): окклюзия/глухость. Срез перестраивается
   * лениво при смене cutoff или частоты устройства.
   */
  class LowPassEffect : public Effect {
  public:
    float cutoff = 18000; ///< Гц
    float q = 0.70710678f;

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_ || cutoff != last_cutoff_ || q != last_q_) {
        filter_ = Biquad::LowPass(static_cast<float>(rate), cutoff, q);
        last_rate_ = rate; last_cutoff_ = cutoff; last_q_ = q;
      }
      filter_.Process(io, frames, channels);
    }

  private:
    Biquad filter_;
    uint32_t last_rate_ = 0;
    float last_cutoff_ = -1, last_q_ = -1;
  };

  /**
   * @brief Реверб Шрёдера (посыл на шину или на источник).
   * Параметры можно менять в рантайме; пересчёт задержек — при смене rate.
   */
  class ReverbEffect : public Effect {
  public:
    float room_size = 0.84f; ///< 0..1 — длина хвоста
    float damping = 0.2f;    ///< 0..1 — глухость
    float wet = 0.3f;
    float dry = 0.7f;

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_ || room_size != last_room_ || damping != last_damp_) {
        reverb_.Init(static_cast<float>(rate), room_size, damping, wet, dry);
        last_rate_ = rate; last_room_ = room_size; last_damp_ = damping;
      }
      reverb_.wet = wet;
      reverb_.dry = dry;
      reverb_.Process(io, frames, channels);
    }

  private:
    SchroederReverb reverb_;
    uint32_t last_rate_ = 0;
    float last_room_ = -1, last_damp_ = -1;
  };

  /**
   * @brief Параметрический HRTF (бинаурал): ITD + head-shadow.
   * Направление задаётся сценой каждый кадр; стерео-вход сводится в моно.
   */
  class HrtfEffect : public Effect {
  public:
    float azimuth = 0; ///< радианы, плюс = справа
    float elevation = 0;

    void SetDirection(float az, float el) { azimuth = az; elevation = el; }

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_) {
        hrtf_.Init(static_cast<float>(rate));
        last_rate_ = rate;
      }
      hrtf_.SetDirection(azimuth, elevation);
      hrtf_.Process(io, frames, channels);
    }

  private:
    ParametricHrtf hrtf_;
    uint32_t last_rate_ = 0;
  };

} // namespace Rinegine::Sound