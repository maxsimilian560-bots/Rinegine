#pragma once
/**
 * @file
 * @brief Бэкенд WASAPI (Windows): shared-mode вывод через IAudioClient
 * (event-driven, float32). Реализация — src/backend/wasapi/context.hpp;
 * на не-Windows собирается заглушка (Available() = false).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

namespace Rinegine::Sound::Wasapi {

  /// Открыть устройство по умолчанию (eRender/eConsole) и подготовить вывод.
  bool Init(const DeviceInitParams& params);
  /// Закрыть устройство (останавливает поток).
  void Shutdown();
  /// Открыто ли устройство.
  bool IsInit();
  /// Сведения об устройстве.
  DeviceInfo GetInfo();
  /// Запустить вывод (IAudioClient::Start).
  bool Start();
  /// Остановить вывод.
  void Stop();
  /// Доступен ли настоящий бэкенд (сборка под Windows).
  bool Available();

} // namespace Rinegine::Sound::Wasapi