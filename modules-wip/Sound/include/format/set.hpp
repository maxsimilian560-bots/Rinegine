#pragma once
/**
 * @file
 * @brief Агрегатор форматов WIP Sound: общий API → WAV → MP3 → FLAC →
 * OGG/Vorbis (последний также содержит диспетчер LoadAudio/OpenDecoder) →
 * MIDI (SMF) → SoundFont 2.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundFormat
 */

#include "api.hpp"
#include "wav.hpp"
#include "mp3.hpp"
#include "flac.hpp"
#include "vorbis.hpp"
#include "midi.hpp"
#include "soundfont.hpp"