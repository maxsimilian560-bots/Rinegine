#pragma once
/**
 * @file
 * @brief Агрегатор платформенного слоя: общий API + X11/Wayland (Linux),
 * Android (NDK); Win32 — следующий этап.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#include "api.hpp"

#if defined(__ANDROID__)
  #include "android/set.hpp"
#elif !defined(_WIN32)
  #include "x11/set.hpp"
  #include "wayland/set.hpp"
#endif