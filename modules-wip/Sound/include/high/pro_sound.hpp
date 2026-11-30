#pragma once
/**
 * @file
 * @brief ProSound — сущность профессиональной работы со звуком: ручная
 * подача буферов в SPSC-кольцо (синтез, DSP-эксперименты, MIDI-рендер в
 * будущем), sample-accurate отложенный старт, счётчик underrun.
 *
 * Производитель — основной поток (Push), потребитель — поток микшера.
 * Нехватка данных = тишина (голос не останавливается).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Ручная подача звука: кольцо float + точное расписание.
  class ProSound : public SoundEntity {
  public:
    ProSound() { spatial = false; }

    /**
     * @brief Подготовить кольцо.
     * @param capacity_frames кадров буфера
     * @param rate частота подаваемых данных (Гц)
     * @param channels 1 или 2 (mono апмиксится при Push)
     */
    void Init(size_t capacity_frames, uint32_t rate = 48000, uint32_t channels = 2) {
      Stop();
      ring_.Init(capacity_frames * 2);
      feed_rate_ = rate ? rate : 48000;
      feed_channels_ = channels == 1 ? 1 : 2;
    }

    /**
     * @brief Подать interleaved float (частота feed_rate). Вернуть принятые
     * кадры (остаток отброшен, если кольцо полно).
     */
    size_t Push(const float* interleaved, uint32_t frames) {
      if (feed_channels_ == 2)
        return ring_.Push(interleaved, static_cast<size_t>(frames) * 2) / 2;
      // mono → stereo
      size_t accepted = 0;
      for (uint32_t i = 0; i < frames; ++i) {
        const float pair[2] = { interleaved[i], interleaved[i] };
        if (ring_.Push(pair, 2) < 2) break;
        ++accepted;
      }
      return accepted;
    }

    /// Запустить голос на кольце (данные подаются через Push).
    bool Play() override {
      if (ring_.data.size() == 0) return false;
      VoiceDesc desc;
      desc.raw = &ring_;
      desc.start_delay = start_delay_;
      return StartVoice(desc);
    }

    /// Отложенный старт: кадров тишины устройства перед первым сэмплом.
    void SetStartDelay(uint64_t frames) { start_delay_ = frames; }

    /// Доступно кадров в кольце.
    size_t Available() const { return ring_.Available() / 2; }

    /// Счётчик нехватки данных (голос должен быть запущен).
    uint64_t Underruns() const {
      return (mixer && voice >= 0) ? mixer->Underruns(voice) : 0;
    }

    uint32_t SourceSampleRate() const override { return feed_rate_; }

  private:
    RingBuffer ring_;
    uint32_t feed_rate_ = 48000;
    uint32_t feed_channels_ = 2;
    uint64_t start_delay_ = 0;
  };

} // namespace Rinegine::Sound