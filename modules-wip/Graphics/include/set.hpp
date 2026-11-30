/**
 * @file
 * @brief Агрегатор заголовков WIP-модуля Graphics.
 *
 * Порядок: зависимости → определения → математика → бэкенды → платформа →
 * средний уровень (диспетчеризация/Renderer) → высокий (Object/Scene) →
 * engine. Старый GLFW-слой low/med/high удалён (дублировал backend/platform).
 */
#pragma once

#include "include.hpp"

#include "defined.hpp"

#include "math/set.hpp"

#include "backend/set.hpp"

#include "platform/set.hpp"

#include "med/set.hpp"

#include "high/set.hpp"

#include "engine.hpp"