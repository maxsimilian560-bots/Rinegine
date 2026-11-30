#pragma once
/**
 * @file
 * @brief Listener — «уши» сцены (аналог Camera в Graphics): позиция,
 * ориентация (forward/up), скорость для Доплера. Конвенции пространства
 * совпадают с Graphics: по умолчанию смотрим вдоль -Z, up = +Y.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

namespace Rinegine::Sound {

  /// Слушатель звуковой сцены.
  struct Listener {
    Kernel::vec3<float> position{ 0, 0, 0 };
    Kernel::vec3<float> forward{ 0, 0, -1 }; ///< куда смотрим
    Kernel::vec3<float> up{ 0, 1, 0 };       ///< верх
    Kernel::vec3<float> velocity{ 0, 0, 0 }; ///< м/с (Доплер)

    /// Базис для DSP-математики.
    ListenerBasis Basis() const {
      ListenerBasis b;
      b.position = position;
      b.forward = forward;
      b.up = up;
      b.velocity = velocity;
      return b;
    }
  };

} // namespace Rinegine::Sound