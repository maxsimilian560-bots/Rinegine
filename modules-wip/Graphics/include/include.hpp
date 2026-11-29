#pragma once
/**
 * @file
 * @brief Внешние зависимости модуля WIP Graphics.
 *
 * Новая архитектура (backend/platform) не использует GLFW и glad:
 *  - OpenGL грузится собственным загрузчиком (backend/opengl/gl.hpp);
 *  - окна создаёт платформенный слой (X11/Wayland/Win32).
 *
 * Зависимости:
 *  - WIP-ядро (типы/контейнеры) — прямой путь, включается идемпотентно;
 *  - FreeType — системный пакет freetype2 (Arch: pacman -S freetype2),
 *    флаг сборки -I/usr/include/freetype2; растр шрифтов для DrawText;
 *  - stb_image/stb_image_write — вендор vendor/include/stb (сабмодуль),
 *    флаг сборки -Ivendor/include; загрузка/сохранение изображений.
 *    Реализация (STB_*_IMPLEMENTATION) компилируется только в TU библиотеки
 *    (определён RinegineLib), пользовательские TU получают декларации.
 *
 * Старый GLFW-слой (low/) подключается только при RG_GRAPHICS_LEGACY_GLFW
 * и требует вендорных glad/GLFW (в новой системе не используются).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Graphics
 */

// WIP-ядро: vec/Array/String/Debug и т.д.
#include "../../Kernel/Kernel.hpp"

// FreeType (системный)
#include <ft2build.h>
#include FT_FREETYPE_H
#include <freetype/ftoutln.h>

// stb (вендор): в библиотеке — с реализацией, у пользователя — декларации
#if defined(RinegineLib)
  #define STB_IMAGE_IMPLEMENTATION
  #define STB_IMAGE_WRITE_IMPLEMENTATION
#endif
#include "stb/stb_image.h"
#include "stb/stb_image_write.h"

#ifdef RG_GRAPHICS_LEGACY_GLFW
  #include <glad/gl.h>
  #include <GLFW/glfw3.h>
  #if defined(GLFW_EXPOSE_NATIVE_WIN32)
    #include <GLFW/glfw3native.h>
  #endif
#endif