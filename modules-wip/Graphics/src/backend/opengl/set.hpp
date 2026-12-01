#pragma once
/**
 * @file
 * @brief Агрегатор реализаций бэкенда OpenGL (unity-сборка).
 *
 * Порядок: загрузчик → шейдеры → платформенный контекст (GLX/WGL/EGL) →
 * нейтральный контекст → буферы → состояние → отрисовка → текстуры → текст.
 * Бэкенд доступен на Linux (GLX), Win32 (WGL) и Android (EGL/GLES3).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#include "gl.hpp"
#include "shader.hpp"
#if defined(__ANDROID__)
  #include "context_egl.hpp"
#elif defined(_WIN32)
  #include "context_wgl.hpp"
#else
  #include "context_glx.hpp"
#endif
#include "context.hpp"
#include "buffer.hpp"
#include "state.hpp"
#include "draw.hpp"
#include "texture.hpp"
#include "text.hpp"