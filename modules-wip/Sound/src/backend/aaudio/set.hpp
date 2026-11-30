#pragma once
/**
 * @file
 * @brief Агрегатор реализаций AAudio: Android → настоящий бэкенд,
 * иначе заглушка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

#if defined(__ANDROID__)
  #include "context.hpp"
#else
  #include "stub.hpp"
#endif