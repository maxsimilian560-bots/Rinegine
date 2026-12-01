#pragma once
/**
 * @file
 * @brief Определения модуля Entity: лог-пост и константы.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "include.hpp"

namespace Rinegine::Entity {

  namespace K = Rinegine::Kernel;

  /// Лог-пост модуля (один на пространство Entity).
  RG_LOGPOST_CREATE_STATIC();

  /// Тип сущности (расширяемо: ИИ/физика/логика позже).
  enum class EntityType {
    Default, ///< обычная сущность (None — макрос X11)
    Player,  ///< управляемая сущность (игрок)
    Static,  ///< неподвижная (стена/пол)
  };

} // namespace Rinegine::Entity