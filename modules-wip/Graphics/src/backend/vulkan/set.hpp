#pragma once
/**
 * @file
 * @brief Агрегатор реализаций бэкенда Vulkan (unity-сборка).
 *
 * Порядок: helpers → шейдеры → контекст → состояние → отрисовка.
 * Поверхность платформенная: Xlib (Linux), Win32 (VK_KHR_win32_surface),
 * Android (VK_KHR_android_surface) — см. vk.hpp CreatePlatformSurface.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "helpers.hpp"
#include "shader.hpp"
#include "context.hpp"
#include "buffer.hpp"
#include "state.hpp"
#include "draw.hpp"
#include "texture.hpp"
#include "text.hpp"