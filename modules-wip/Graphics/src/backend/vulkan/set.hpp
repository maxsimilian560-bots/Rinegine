#pragma once
/**
 * @file
 * @brief Агрегатор реализаций бэкенда Vulkan (unity-сборка).
 *
 * Порядок: helpers → шейдеры → контекст → состояние → отрисовка.
 * На Win32 (до этапа win32-поверхности) — заглушка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#ifndef RG_VULKAN_UNAVAILABLE
#include "helpers.hpp"
#include "shader.hpp"
#include "context.hpp"
#include "buffer.hpp"
#include "state.hpp"
#include "draw.hpp"
#include "texture.hpp"
#include "text.hpp"
#else
#include "stub.hpp"
#endif
