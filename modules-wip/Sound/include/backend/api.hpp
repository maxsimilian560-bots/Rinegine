#pragma once
/**
 * @file
 * @brief Универсальный API звуковых бэкендов: общие типы и контракт имён.
 *
 * Каждый бэкенд — отдельное пространство имён
 * (Rinegine::Sound::Alsa / ::Wasapi / ::AAudio) с ОДИНАКОВЫМИ именами
 * функций и семантикой (образец — Graphics backend/api.hpp).
 *
 * Контракт:
 *  - Init(const DeviceInitParams&) / Shutdown() / IsInit() / GetInfo()
 *  - Start() / Stop() / Available()
 *
 * Модель вывода: устройство тянет звук callback'ом pull (interleaved
 * float32, стерео) из своего потока/сервиса. Микшер (med/mixer.hpp)
 * вызывается внутри pull; бэкенды не знают о голосах/эффектах.
 *
 * Конвенции:
 *  - внутренний формат — float32 interleaved, [-1, 1];
 *  - каналов всегда 2 (микшер стерео; mono-источники апмиксятся);
 *  - частота устройства может отличаться от запрошенной (GetInfo()).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

namespace Rinegine::Sound {

  /**
   * @brief Callback вывода: заполнить interleaved float [frames*2].
   * Вызывается из потока бэкенда; должен быть быстрым и без блокировок
   * дольше периода. user — произвольный контекст (микшер/сцена).
   */
  using PullCallback = void (*)(float* interleaved, uint32_t frames, void* user);

  /// Параметры инициализации устройства.
  struct DeviceInitParams {
    uint32_t sample_rate = 48000;  ///< желаемая частота (0 = 48000)
    uint32_t channels = 2;         ///< только 2 (стерео-микшер)
    uint32_t period_frames = 256;  ///< кадров на период/callback
    uint32_t periods = 4;          ///< периодов в буфере устройства
    Kernel::String device_name;    ///< "" = системное устройство; ALSA: "null" для headless
    PullCallback pull = nullptr;   ///< callback вывода (обязателен)
    void* user = nullptr;          ///< контекст callback
  };

  /// Сведения об открытом устройстве.
  struct DeviceInfo {
    Kernel::String name;          ///< имя устройства/бэкенда
    Kernel::String backend;       ///< "ALSA" / "WASAPI" / "AAudio"
    uint32_t sample_rate = 0;     ///< фактическая частота
    uint32_t channels = 0;        ///< фактических каналов
    uint32_t period_frames = 0;   ///< фактический период
    uint32_t buffer_frames = 0;   ///< фактический буфер
  };

} // namespace Rinegine::Sound