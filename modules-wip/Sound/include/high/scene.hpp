#pragma once
/**
 * @file
 * @brief AudioScene — звуковая сцена (образец — Graphics Scene): владеет
 * сущностями, слушателем, мастер-цепочкой и микшером; подключает устройство
 * вывода. Update(dt) синхронизирует 3D-параметры; Mix вызывается устройством
 * (или напрямую для offline-рендера в тестах).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Звуковая сцена: сущности + слушатель + мастер + микшер + устройство.
  class AudioScene {
  public:
    Listener listener;      ///< «уши» сцены
    EffectChain master;     ///< мастер-цепочка (реверб-посыл и т.п.)
    Mixer mixer;            ///< микшер голосов

    AudioScene() = default;
    ~AudioScene() { Clear(); }

    AudioScene(const AudioScene&) = delete;
    AudioScene& operator=(const AudioScene&) = delete;

    /// Offline-инициализация (тесты/рендер в буфер без устройства).
    void Init(uint32_t sample_rate = 48000, uint32_t period_frames = 256) {
      mixer.Init(sample_rate, period_frames);
      mixer.SetMasterChain(&master);
    }

    /**
     * @brief Открыть устройство вывода и привязать микшер к его частоте.
     * pull устройства → Mix сцены. device_name "" = системное устройство.
     */
    bool InitDevice(Api api, DeviceInitParams params = DeviceInitParams()) {
      params.pull = &AudioScene::PullThunk;
      params.user = this;
      SoundDevice& dev = GetSoundDevice();
      if (!dev.Init(api, params)) return false;
      Init(dev.SampleRate(), dev.PeriodFrames());
      return dev.Start();
    }

    /// Закрыть устройство (сущности остаются).
    void ShutdownDevice() { GetSoundDevice().Shutdown(); }

    /// Добавить сущность (сцена владеет; Remove/Clear удаляют).
    void Add(SoundEntity* entity) {
      if (!entity) return;
      entity->mixer = &mixer;
      entities_.push_back(entity);
    }

    /// Убрать и удалить сущность.
    void Remove(SoundEntity* entity) {
      for (size_t i = 0; i < entities_.size(); ++i) {
        if (entities_[i] == entity) {
          entity->Stop();
          delete entity;
          entities_.erase(i);
          return;
        }
      }
    }

    /// Удалить все сущности.
    void Clear() {
      for (size_t i = 0; i < entities_.size(); ++i) {
        entities_[i]->Stop();
        delete entities_[i];
      }
      entities_.clear();
    }

    /// Число сущностей.
    size_t Count() const { return entities_.size(); }

    /// Сущность по индексу.
    SoundEntity* At(size_t index) {
      return index < entities_.size() ? entities_[index] : nullptr;
    }

    /// Кадровая синхронизация всех сущностей (3D, fade, вариации).
    void Update(float dt) {
      for (size_t i = 0; i < entities_.size(); ++i)
        entities_[i]->Update(dt, listener);
    }

    /// Смикшировать frames кадров (interleaved float стерео).
    void Mix(float* out, uint32_t frames) { mixer.Mix(out, frames); }

  private:
    /// Callback устройства → микшер сцены.
    static void PullThunk(float* out, uint32_t frames, void* user) {
      static_cast<AudioScene*>(user)->Mix(out, frames);
    }

    Kernel::Array<SoundEntity*> entities_; ///< владеет
  };

} // namespace Rinegine::Sound