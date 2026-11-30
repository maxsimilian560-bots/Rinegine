#pragma once
/**
 * @file
 * @brief Зависимости реализаций WIP Sound (unity-сборка).
 *
 * Заголовки модуля уже включены через include/set.hpp; здесь — только
 * системные заголовки, нужные бэкендам (потоки/ALSA/WASAPI/AAudio
 * подключаются в своих context.hpp под платформенными guard'ами).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

#include "../include/set.hpp"