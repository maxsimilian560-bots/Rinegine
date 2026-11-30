#pragma once
/**
 * @file
 * @brief Агрегатор реализаций ALSA: настоящий бэкенд при наличии
 * alsa-lib (__has_include) на Linux, иначе заглушка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

#if defined(__linux__) && !defined(__ANDROID__) && defined(__has_include)
  #if __has_include(<alsa/asoundlib.h>)
    #include "context.hpp"
  #else
    #include "stub.hpp"
  #endif
#else
  #include "stub.hpp"
#endif