#pragma once
/**
 * @file
 * @brief Агрегатор реализаций бэкенда OpenGL (unity-сборка).
 *
 * Порядок: загрузчик → шейдеры → контекст → буферы → состояние → отрисовка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "gl.hpp"
#include "shader.hpp"
#include "context.hpp"
#include "buffer.hpp"
#include "state.hpp"
#include "draw.hpp"
#include "texture.hpp"
#include "text.hpp"