#pragma once
/**
 * @file
 * @brief Высокий уровень WIP Sound: эффекты → слушатель → иерархия
 * SoundEntity (GameSound/Music/Ambient/ProSound) → AudioScene →
 * MIDI/SoundFont-синтезатор.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

#include "effect.hpp"
#include "listener.hpp"
#include "entity.hpp"
#include "game_sound.hpp"
#include "music.hpp"
#include "ambient.hpp"
#include "pro_sound.hpp"
#include "scene.hpp"
#include "synth.hpp"