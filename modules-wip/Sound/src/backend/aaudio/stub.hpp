#pragma once
/**
 * @file
 * @brief Заглушка бэкенда AAudio (сборка не под Android).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

namespace Rinegine::Sound::AAudio {

  bool Init(const DeviceInitParams&) { return false; }
  void Shutdown() {}
  bool IsInit() { return false; }
  DeviceInfo GetInfo() { return DeviceInfo(); }
  bool Start() { return false; }
  void Stop() {}
  bool Available() { return false; }

} // namespace Rinegine::Sound::AAudio