#pragma once
/**
 * @file
 * @brief Агрегатор реализаций платформенного слоя (unity-сборка).
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsPlatform
 */

#if defined(__ANDROID__)
  // Android-платформа header-only (include/platform/android).
#elif !defined(_WIN32)
  #include "x11/set.hpp"
  #include "wayland/set.hpp"
#endif