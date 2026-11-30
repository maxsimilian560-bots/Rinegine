#pragma once
/**
 * @file
 * @brief GameSound — простая игровая сущность: короткий позиционный SFX
 * (выстрел, шаг, удар) из AudioClip. По умолчанию spatial=true, loop=false;
 * голос сам останавливается по конце клипа (fire-and-forget).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Игровой звук: клип в памяти, одноразовое или зацикленное воспроизведение.
  class GameSound : public SoundEntity {
  public:
    const AudioClip* clip = nullptr; ///< источник (не владеет)

    GameSound() { spatial = true; }
    explicit GameSound(const AudioClip* source) : clip(source) { spatial = true; }

    /// Установить клип (останавливает текущий голос).
    void SetClip(const AudioClip* source) {
      Stop();
      clip = source;
    }

    /// Запустить с начала клипа.
    bool Play() override {
      if (!clip || clip->FrameCount() == 0) return false;
      VoiceDesc desc;
      desc.clip = clip;
      return StartVoice(desc);
    }

    uint32_t SourceSampleRate() const override {
      return clip && clip->sample_rate ? clip->sample_rate : 48000;
    }
  };

} // namespace Rinegine::Sound