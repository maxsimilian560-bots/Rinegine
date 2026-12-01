#pragma once
/**
 * @file
 * @brief Внешние зависимости модуля WIP Entity.
 *
 * Entity — интегратор Graphics + Sound: сущность мира объединяет
 * графику, звук и (в будущем) ИИ/физику/логику через компоненты.
 * Зависимости — WIP Graphics и WIP Sound (оба включают WIP-ядро
 * идемпотентно). Реализации Graphics/Sound живут в их библиотеках;
 * Entity использует их высокий уровень (Object/Scene/Camera,
 * SoundEntity/AudioScene).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Entity
 */

#include "../../Graphics/include/set.hpp"
#include "../../Sound/include/set.hpp"