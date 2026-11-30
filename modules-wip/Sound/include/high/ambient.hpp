#pragma once
/**
 * @file
 * @brief Ambient — сущность эмбиента: зацикленный позиционный звук зоны
 * (костёр, река, ветер). Внутри inner_radius — полная громкость, дальше
 * линейный спад до max_distance. Лёгкая вариация высоты на каждом лупе
 * (детерминированный LCG) убирает «заезженность» петли.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Эмбиент-зона: луп + линейное затухание + вариация высоты.
  class Ambient : public GameSound {
  public:
    float inner_radius = 2;    ///< м: внутри — полная громкость
    float pitch_variance = 0;  ///< ± доля высоты на луп (0 = выключено)

    Ambient() {
      spatial = true;
      loop = true;
      attenuation = AttenuationModel::Linear;
    }
    explicit Ambient(const AudioClip* source) : Ambient() { clip = source; }

    /// Запуск: зона = [inner_radius, max_distance].
    bool Play() override {
      min_distance = inner_radius;
      loop_timer_ = 0;
      return GameSound::Play();
    }

    /// Вариация высоты раз в период лупа + синхронизация 3D.
    void Update(float dt, const Listener& listener) override {
      if (IsPlaying() && pitch_variance > 0 && clip && clip->FrameCount() > 0) {
        const double loop_seconds = static_cast<double>(clip->FrameCount()) /
          (static_cast<double>(clip->sample_rate) * (pitch > 0 ? pitch : 1));
        loop_timer_ += dt;
        if (loop_seconds > 0 && loop_timer_ >= loop_seconds) {
          loop_timer_ -= loop_seconds;
          // LCG (детерминированный): состояние → [-1, 1]
          lcg_ = lcg_ * 1664525u + 1013904223u;
          const float r = static_cast<float>(lcg_ >> 8) / 8388608.0f - 1.0f;
          pitch_offset_ = r * pitch_variance;
        }
      }
      SyncSpatial(listener);
    }

    /// Эффективная высота с учётом вариации.
    float EffectivePitch() const override { return pitch + pitch_offset_; }

  private:
    float pitch_offset_ = 0;
    float loop_timer_ = 0;
    uint32_t lcg_ = 12345;
  };

} // namespace Rinegine::Sound