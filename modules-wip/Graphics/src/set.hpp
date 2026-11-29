#pragma once
/**
 * @file
 * @brief Агрегатор реализаций WIP-модуля Graphics (unity-сборка).
 *
 * Старый GLFW-слой (low/med/high) — только при RG_GRAPHICS_LEGACY_GLFW.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

#include "include.hpp"

#include "defined.hpp"

#include "backend/set.hpp"

#include "platform/set.hpp"

#include "engine.hpp"

#ifdef RG_GRAPHICS_LEGACY_GLFW
  #include "low/set.hpp"
  #include "med/set.hpp"
  #include "high/set.hpp"
#endif