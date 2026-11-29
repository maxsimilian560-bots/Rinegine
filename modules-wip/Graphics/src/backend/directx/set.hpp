#pragma once
/**
 * @file
 * @brief Агрегатор реализаций бэкенда DirectX (unity-сборка).
 *
 * Win32: Direct3D 11. Остальные платформы: заглушка.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup GraphicsBackend
 */

#if defined(_WIN32)
  #include "d3d11.hpp"
#else
  #include "stub.hpp"
#endif