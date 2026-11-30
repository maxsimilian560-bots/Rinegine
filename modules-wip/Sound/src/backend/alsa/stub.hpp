#pragma once
/**
 * @file
 * @brief Заглушка бэкенда ALSA (нет alsa-lib при сборке или не-Linux).
 * Init всегда false; модуль остаётся работоспособным (offline-микшер).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

namespace Rinegine::Sound::Alsa {

  bool Init(const DeviceInitParams&) { return false; }
  void Shutdown() {}
  bool IsInit() { return false; }
  DeviceInfo GetInfo() { return DeviceInfo(); }
  bool Start() { return false; }
  void Stop() {}
  bool Available() { return false; }

} // namespace Rinegine::Sound::Alsa