#pragma once
/**
 * @file
 * @brief Бэкенд AAudio (Android, API 26+): низколатентный вывод через
 * AAudioStream с data-callback (float32). Реализация —
 * src/backend/aaudio/context.hpp; на не-Android — заглушка.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

namespace Rinegine::Sound::AAudio {

  /// Открыть поток вывода (AAUDIO_PERFORMANCE_MODE_LOW_LATENCY).
  bool Init(const DeviceInitParams& params);
  /// Закрыть поток.
  void Shutdown();
  /// Открыт ли поток.
  bool IsInit();
  /// Сведения о потоке.
  DeviceInfo GetInfo();
  /// Запустить вывод (AAudioStream_requestStart).
  bool Start();
  /// Остановить вывод.
  void Stop();
  /// Доступен ли настоящий бэкенд (сборка под Android).
  bool Available();

} // namespace Rinegine::Sound::AAudio