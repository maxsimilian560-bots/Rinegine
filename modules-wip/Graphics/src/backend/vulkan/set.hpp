#pragma once
/**
 * @file
 * @brief Агрегатор реализаций бэкенда Vulkan (unity-сборка).
 *
 * Порядок: helpers → шейдеры → контекст → состояние → отрисовка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "helpers.hpp"
#include "shader.hpp"
#include "context.hpp"
#include "state.hpp"
#include "draw.hpp"