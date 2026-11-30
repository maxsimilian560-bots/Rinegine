#pragma once
/**
 * @file
 * @brief Диспетчеризация звуковых бэкендов (средний уровень).
 *
 * BackendApi — таблица указателей на функции универсального контракта
 * (backend/api.hpp); GetBackendApi(Api) отдаёт таблицу ALSA/WASAPI/AAudio.
 * SoundDevice (med/device.hpp) вызывает текущую таблицу; переключение
 * бэкенда в рантайме — подмена таблицы + переинициализация устройства
 * (голоса микшера при этом не теряются).
 *
 * На платформах, где бэкенд не собран (нет alsa-lib, не-Windows,
 * не-Android), ячейки указывают на безопасные заглушки detail::Stub*.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Лог-пост средне/высокого уровня (один на пространство Sound).
  inline Kernel::LogPost RG_HIDDEN_LOGPOST;

  /// Идентификатор звукового бэкенда.
  enum class Api {
    Alsa,    ///< ALSA (Linux)
    Wasapi,  ///< WASAPI shared (Windows)
    AAudio   ///< AAudio (Android, API 26+)
  };

  /// Имя бэкенда ("ALSA"/"WASAPI"/"AAudio").
  inline const char* ApiName(Api api) {
    switch (api) {
      case Api::Alsa: return "ALSA";
      case Api::Wasapi: return "WASAPI";
      case Api::AAudio: return "AAudio";
    }
    return "?";
  }

  /// Бэкенд текущей платформы по умолчанию.
  inline Api DefaultApi() {
#if defined(__ANDROID__)
    return Api::AAudio;
#elif defined(_WIN32)
    return Api::Wasapi;
#else
    return Api::Alsa;
#endif
  }

  namespace detail {
    // Заглушки недоступных бэкендов: Init всегда false, остальные no-op.
    inline bool StubInit(const DeviceInitParams&) { return false; }
    inline void StubShutdown() {}
    inline bool StubIsInit() { return false; }
    inline DeviceInfo StubGetInfo() { return DeviceInfo(); }
    inline bool StubStart() { return false; }
    inline void StubStop() {}
    inline bool StubAvailable() { return false; }
  } // namespace detail

  /// Таблица указателей на функции универсального контракта.
  struct BackendApi {
    bool (*Init)(const DeviceInitParams&);
    void (*Shutdown)();
    bool (*IsInit)();
    DeviceInfo (*GetInfo)();
    bool (*Start)();
    void (*Stop)();
    bool (*Available)();
  };

  /// Таблица бэкенда (недоступный бэкенд → заглушки).
  inline const BackendApi& GetBackendApi(Api api) {
    static const BackendApi alsa = {
      Alsa::Init, Alsa::Shutdown, Alsa::IsInit, Alsa::GetInfo,
      Alsa::Start, Alsa::Stop, Alsa::Available
    };
    static const BackendApi wasapi = {
      Wasapi::Init, Wasapi::Shutdown, Wasapi::IsInit, Wasapi::GetInfo,
      Wasapi::Start, Wasapi::Stop, Wasapi::Available
    };
    static const BackendApi aaudio = {
      AAudio::Init, AAudio::Shutdown, AAudio::IsInit, AAudio::GetInfo,
      AAudio::Start, AAudio::Stop, AAudio::Available
    };
    static const BackendApi stub = {
      detail::StubInit, detail::StubShutdown, detail::StubIsInit,
      detail::StubGetInfo, detail::StubStart, detail::StubStop,
      detail::StubAvailable
    };
    switch (api) {
      case Api::Alsa: return alsa;
      case Api::Wasapi: return wasapi;
      case Api::AAudio: return aaudio;
    }
    return stub;
  }

} // namespace Rinegine::Sound