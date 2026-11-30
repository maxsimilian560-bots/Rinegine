#pragma once
/**
 * @file
 * @brief Агрегатор реализаций WASAPI: Windows → настоящий бэкенд,
 * иначе заглушка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

#if defined(_WIN32)
  #include "context.hpp"
#else
  #include "stub.hpp"
#endif