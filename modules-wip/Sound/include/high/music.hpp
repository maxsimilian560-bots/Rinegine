#pragma once
/**
 * @file
 * @brief Music — сущность фоновой музыки: стриминговый декодер (OGG/WAV),
 * не-позиционная по умолчанию, луп, кроссфейд между треками.
 *
 * Декодирование идёт в потоке микшера порциями; основной поток управляет
 * только состоянием (Play/SetTrack/fade).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Фоновая музыка со стримингом и кроссфейдом.
  class Music : public SoundEntity {
  public:
    float fade_time = 1.0f; ///< секунд на fade-in/out (0 = мгновенно)

    Music() { spatial = false; loop = true; }
    ~Music() override { Close(); }

    /// Открыть трек (декодер по расширению). false = ошибка формата.
    bool Open(const Kernel::String& path) {
      Close();
      decoder_ = OpenDecoder(path);
      if (!decoder_) return false;
      path_ = path;
      return true;
    }

    /// Запустить стриминг с начала.
    bool Play() override {
      if (!decoder_) return false;
      decoder_->Seek(0);
      VoiceDesc desc;
      desc.stream = decoder_;
      fade_state_ = FadeIn;
      fade_gain_ = fade_time > 0 ? 0.0f : 1.0f;
      return StartVoice(desc);
    }

    /**
     * @brief Сменить трек с кроссфейдом: текущий плавно гаснет, новый
     * плавно нарастает. Если не играет — просто открывает и запускает.
     */
    void SetTrack(const Kernel::String& path, float crossfade_seconds = -1) {
      if (crossfade_seconds >= 0) fade_time = crossfade_seconds;
      if (!IsPlaying()) {
        if (Open(path)) Play();
        return;
      }
      pending_path_ = path;
      fade_state_ = FadeOut;
      if (fade_time <= 0) SwapPending();
    }

    /// Закрыть трек и остановить голос.
    void Close() {
      Stop();
      if (decoder_) { delete decoder_; decoder_ = nullptr; }
      path_.clear();
      pending_path_.clear();
      fade_state_ = Idle;
      fade_gain_ = 1;
    }

    /// Текущий путь трека.
    const Kernel::String& track() const { return path_; }

    /// Кадровая огибающая fade (вызывается сценой).
    void Update(float dt, const Listener& listener) override {
      if (fade_state_ == FadeIn) {
        fade_gain_ += fade_time > 0 ? dt / fade_time : 1.0f;
        if (fade_gain_ >= 1.0f) { fade_gain_ = 1.0f; fade_state_ = Idle; }
      }
      else if (fade_state_ == FadeOut) {
        fade_gain_ -= fade_time > 0 ? dt / fade_time : 1.0f;
        if (fade_gain_ <= 0.0f) {
          fade_gain_ = 0.0f;
          SwapPending();
        }
      }
      SyncSpatial(listener);
    }

    uint32_t SourceSampleRate() const override {
      return decoder_ && decoder_->sample_rate() ? decoder_->sample_rate() : 48000;
    }

    float GainScale() const override { return fade_gain_; }

  private:
    enum FadeState { Idle, FadeIn, FadeOut };

    /// Погасший трек → открыть отложенный и нарастить громкость.
    void SwapPending() {
      if (pending_path_.empty()) { fade_state_ = Idle; return; }
      const Kernel::String path = pending_path_;
      pending_path_.clear();
      Stop();
      if (decoder_) { delete decoder_; decoder_ = nullptr; }
      decoder_ = OpenDecoder(path);
      if (!decoder_) { fade_state_ = Idle; fade_gain_ = 1; return; }
      path_ = path;
      VoiceDesc desc;
      desc.stream = decoder_;
      StartVoice(desc);
      fade_state_ = FadeIn;
      fade_gain_ = fade_time > 0 ? 0.0f : 1.0f;
    }

    Decoder* decoder_ = nullptr; ///< владеет
    Kernel::String path_;
    Kernel::String pending_path_;
    FadeState fade_state_ = Idle;
    float fade_gain_ = 1;
  };

} // namespace Rinegine::Sound