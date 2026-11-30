#pragma once
/**
 * @file
 * @brief SoundDevice (средний уровень): синглтон устройства вывода поверх
 * диспетчера бэкендов. Образец — Graphics Renderer/GetRenderer.
 *
 * SwitchBackend меняет бэкенд в рантайме: устройство останавливается и
 * переоткрывается, микшер и голоса не теряются (аналог переключения
 * графического API на границе кадра; для звука граница — остановленный
 * поток вывода).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Устройство вывода звука (синглтон, доступ через GetSoundDevice()).
  class SoundDevice {
  public:
    /// Открыть устройство бэкенда api (pull обязателен, каналов 2).
    bool Init(Api api, const DeviceInitParams& params) {
      if (init_) Shutdown();
      if (!params.pull || params.channels != 2) {
        RG_LOGPOST_ERROR_SILENT("SoundDevice: pull callback and 2 channels required");
        return false;
      }
      const BackendApi& be = GetBackendApi(api);
      if (!be.Available()) {
        RG_LOGPOST_ERROR_SILENT((Kernel::String("SoundDevice: backend unavailable: ")
          + ApiName(api)).c_str());
        return false;
      }
      DeviceInitParams p = params;
      if (p.sample_rate == 0) p.sample_rate = 48000;
      if (p.period_frames == 0) p.period_frames = 256;
      if (p.periods == 0) p.periods = 4;
      if (!be.Init(p)) {
        RG_LOGPOST_ERROR_SILENT((Kernel::String("SoundDevice: Init failed: ")
          + ApiName(api)).c_str());
        return false;
      }
      api_ = api;
      init_ = true;
      info_ = be.GetInfo();
      RG_LOGPOST_INFO_SILENT((Kernel::String("SoundDevice: opened ")
        + ApiName(api) + " " + info_.name).c_str());
      return true;
    }

    /// Закрыть устройство.
    void Shutdown() {
      if (!init_) return;
      const BackendApi& be = GetBackendApi(api_);
      be.Stop();
      be.Shutdown();
      init_ = false;
      running_ = false;
      info_ = DeviceInfo();
    }

    /// Запустить вывод.
    bool Start() {
      if (!init_) return false;
      if (running_) return true;
      if (!GetBackendApi(api_).Start()) return false;
      running_ = true;
      return true;
    }

    /// Остановить вывод (устройство остаётся открытым).
    void Stop() {
      if (!init_ || !running_) return;
      GetBackendApi(api_).Stop();
      running_ = false;
    }

    /**
     * @brief Сменить бэкенд в рантайме (устройство переоткрывается).
     * Голоса микшера продолжают жить; частота нового устройства может
     * отличаться — микшер пересчитывает rate голосов через сцену.
     */
    bool SwitchBackend(Api api, const DeviceInitParams& params) {
      if (init_ && api == api_) return true;
      const bool was_running = running_;
      Shutdown();
      if (!Init(api, params)) return false;
      if (was_running) return Start();
      return true;
    }

    Api CurrentApi() const { return api_; }
    bool IsInit() const { return init_; }
    bool IsRunning() const { return running_; }
    const DeviceInfo& GetInfo() const { return info_; }
    uint32_t SampleRate() const { return info_.sample_rate; }
    uint32_t PeriodFrames() const { return info_.period_frames; }

  private:
    Api api_ = DefaultApi();
    bool init_ = false;
    bool running_ = false;
    DeviceInfo info_;
  };

  /// Глобальное устройство вывода (как GetRenderer в Graphics).
  inline SoundDevice& GetSoundDevice() {
    static SoundDevice device;
    return device;
  }

} // namespace Rinegine::Sound