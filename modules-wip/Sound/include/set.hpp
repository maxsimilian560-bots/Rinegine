/**
 * @file
 * @brief Агрегатор заголовков WIP-модуля Sound.
 *
 * Порядок: зависимости → DSP → форматы → бэкенды → средний уровень
 * (диспетчер/микшер/устройство) → высокий (эффекты/сущности/сцена).
 */
#pragma once

#include "include.hpp"

#include "dsp/set.hpp"

#include "format/set.hpp"

#include "backend/set.hpp"

#include "med/set.hpp"

#include "high/set.hpp"