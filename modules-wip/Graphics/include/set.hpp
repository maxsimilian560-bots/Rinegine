/**
 * @file
 * @brief Агрегатор заголовков WIP-модуля Graphics.
 *
 * Порядок: зависимости → определения → математика → бэкенды → engine.
 * Старый GLFW-слой (low/med/high) — только при RG_GRAPHICS_LEGACY_GLFW.
 */
#pragma once

#include "include.hpp"

#include "defined.hpp"

#include "math/set.hpp"

#include "backend/set.hpp"

#include "platform/set.hpp"

#include "engine.hpp"

#ifdef RG_GRAPHICS_LEGACY_GLFW
  #include "low/set.hpp"
  #include "med/set.hpp"
  #include "high/set.hpp"
#endif