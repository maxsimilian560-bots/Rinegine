#pragma once
/**
 * @file
 * @brief Агрегатор DSP-слоя WIP Sound: математика → фильтры → задержки →
 * компрессор → реверб → HRTF (модель + датасеты) → база эффектов.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundDsp
 */

#include "math.hpp"
#include "filter.hpp"
#include "delay.hpp"
#include "compressor.hpp"
#include "reverb.hpp"
#include "hrtf.hpp"
#include "hrtf_dataset.hpp"
#include "effect.hpp"