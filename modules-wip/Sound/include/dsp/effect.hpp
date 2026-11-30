#pragma once
/**
 * @file
 * @brief База эффектов звука: Effect + EffectChain. Эффекты — обработчики
 * interleaved float-буфера; цепочки вешаются на звуковые сущности и на
 * мастер-шину микшера (3D-звук = цепочка эффектов над сущностью).
 *
 * Конкретные эффекты (Gain/Panner/LowPass/Reverb/Hrtf) — high/effect.hpp.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

namespace Rinegine::Sound {

  /**
   * @brief Базовый эффект: inplace-обработка стерео float-буфера.
   * Наследники переопределяют Process; enabled=false пропускает обработку.
   */
  class Effect {
  public:
    bool enabled = true; ///< выключенный эффект не вызывается

    virtual ~Effect() = default;

    /**
     * @brief Обработать буфер.
     * @param io interleaved float [frames*channels]
     * @param frames кадров
     * @param channels каналов (<= MaxChannels)
     * @param rate частота дискретизации устройства (Гц)
     */
    virtual void Process(float* io, uint32_t frames, uint32_t channels,
                         uint32_t rate) = 0;
  };

  /// Цепочка эффектов (не владеет указателями; порядок = порядок добавления).
  struct EffectChain {
    Kernel::Array<Effect*> effects;

    /// Добавить эффект в конец цепочки.
    void Add(Effect* effect) { if (effect) effects.push_back(effect); }

    /// Очистить цепочку (сами эффекты не удаляются).
    void Clear() { effects.clear(); }

    /// Прогнать буфер через все включённые эффекты.
    void Process(float* io, uint32_t frames, uint32_t channels, uint32_t rate) {
      for (size_t i = 0; i < effects.size(); ++i)
        if (effects[i] && effects[i]->enabled)
          effects[i]->Process(io, frames, channels, rate);
    }
  };

} // namespace Rinegine::Sound