#pragma once
/**
 * @file
 * @brief Бэкенд ALSA (Linux): прямой вывод в snd_pcm (системный звук,
 * без OpenAL/PulseAudio). Реализация — src/backend/alsa/context.hpp;
 * при отсутствии alsa-lib собирается заглушка (Available() = false).
 *
 * Устройство по умолчанию — "default"; для headless-тестов — "null"
 * (ALSA null-плагин, звук уходит в никуда, callback работает).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

namespace Rinegine::Sound::Alsa {

  /// Открыть устройство и подготовить поток вывода (pull обязателен).
  bool Init(const DeviceInitParams& params);
  /// Закрыть устройство (останавливает поток).
  void Shutdown();
  /// Открыто ли устройство.
  bool IsInit();
  /// Сведения об устройстве (фактические частота/период/буфер).
  DeviceInfo GetInfo();
  /// Запустить вывод (поток тянет pull).
  bool Start();
  /// Остановить вывод.
  void Stop();
  /// Доступен ли настоящий бэкенд (alsa-lib найдена при сборке).
  bool Available();

} // namespace Rinegine::Sound::Alsa