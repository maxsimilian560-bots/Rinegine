#pragma once
/**
 * @file
 * @brief Конкретные эффекты звука (цепочки над сущностями и мастер-шиной):
 * Gain, Panner (equal-power), LowPass (окклюзия), Delay (эхо), Chorus,
 * Compressor, Reverb (Шрёдер), Hrtf (параметрический бинаурал),
 * HrtfDataset (бинаурал на внешнем датасете). База — dsp/effect.hpp.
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
   * @brief Эхо (задержка с обратной связью). Параметры можно менять в
   * рантайме; пересчёт линии — при смене rate/времени/обратной связи.
   */
  class DelayEffect : public Effect {
  public:
    float time_ms = 250.0f;  ///< задержка первого эха (мс)
    float feedback = 0.35f;  ///< 0..0.95 — затухание повторов
    float wet = 0.3f;
    float dry = 0.7f;

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_ || time_ms != last_time_ || feedback != last_fb_) {
        echo_.Init(static_cast<float>(rate), time_ms, feedback, wet, dry);
        last_rate_ = rate; last_time_ = time_ms; last_fb_ = feedback;
      }
      echo_.wet = wet;
      echo_.dry = dry;
      echo_.Process(io, frames, channels);
    }

  private:
    Echo echo_;
    uint32_t last_rate_ = 0;
    float last_time_ = -1, last_fb_ = -1;
  };

  /**
   * @brief Хорус (модулируемая задержка, LFO на канал со сдвигом фазы).
   */
  class ChorusEffect : public Effect {
  public:
    float delay_ms = 15.0f; ///< центральная задержка (мс)
    float depth_ms = 3.0f;  ///< амплитуда модуляции (мс)
    float rate_hz = 0.8f;   ///< частота LFO (Гц)
    float wet = 0.5f;
    float dry = 0.5f;

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_ || delay_ms != last_base_ || depth_ms != last_depth_
          || rate_hz != last_lfo_) {
        chorus_.Init(static_cast<float>(rate), delay_ms, depth_ms, rate_hz, wet, dry);
        last_rate_ = rate; last_base_ = delay_ms;
        last_depth_ = depth_ms; last_lfo_ = rate_hz;
      }
      chorus_.wet = wet;
      chorus_.dry = dry;
      chorus_.Process(io, frames, channels);
    }

  private:
    Chorus chorus_;
    uint32_t last_rate_ = 0;
    float last_base_ = -1, last_depth_ = -1, last_lfo_ = -1;
  };

  /**
   * @brief Компрессор динамики (порог/степень/атака/восстановление/makeup).
   */
  class CompressorEffect : public Effect {
  public:
    float threshold_db = -12.0f;
    float ratio = 4.0f;
    float attack_ms = 5.0f;
    float release_ms = 50.0f;
    float makeup_db = 0.0f;

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_ || threshold_db != last_thr_ || ratio != last_ratio_
          || attack_ms != last_att_ || release_ms != last_rel_) {
        comp_.Init(static_cast<float>(rate), threshold_db, ratio,
                   attack_ms, release_ms, makeup_db);
        last_rate_ = rate; last_thr_ = threshold_db; last_ratio_ = ratio;
        last_att_ = attack_ms; last_rel_ = release_ms;
      }
      comp_.makeup_db = makeup_db;
      comp_.Process(io, frames, channels);
    }

    /// Текущее ослабление в dB (<= 0) — для метров.
    float GainReductionDb() const { return comp_.GainReductionDb(); }

  private:
    Compressor comp_;
    uint32_t last_rate_ = 0;
    float last_thr_ = 1e30f, last_ratio_ = -1, last_att_ = -1, last_rel_ = -1;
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

  /**
   * @brief Бинаурал на внешнем датасете HRIR (свёртка + интерполяция
   * направлений). dataset не задаётся/пуст → параметрическая модель.
   * Датасетом владеет вызывающий; смена датасета — до первого Process.
   */
  class HrtfDatasetEffect : public Effect {
  public:
    const HrtfDataset* dataset = nullptr;
    float azimuth = 0; ///< радианы, плюс = справа
    float elevation = 0;

    void SetDirection(float az, float el) { azimuth = az; elevation = el; }

    /// @copydoc Effect::Process
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) override {
      if (rate != last_rate_ || dataset != last_dataset_) {
        hrtf_.dataset = dataset;
        hrtf_.Init(static_cast<float>(rate));
        last_rate_ = rate; last_dataset_ = dataset;
      }
      hrtf_.SetDirection(azimuth, elevation);
      hrtf_.Process(io, frames, channels);
    }

  private:
    DatasetHrtf hrtf_;
    uint32_t last_rate_ = 0;
    const HrtfDataset* last_dataset_ = nullptr;
  };

} // namespace Rinegine::Sound