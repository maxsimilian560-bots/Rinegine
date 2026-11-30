#pragma once
/**
 * @file
 * @brief Зависимости WIP V2: ядро (определяет RG_SYS_*) + платформенные
 * заголовки системной памяти.
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup WIP
 */

#include <Rinegine/Kernel>

#if defined(RG_SYS_WINDOWS)
#include <windows.h>
#elif defined(RG_SYS_LINUX) || defined(__ANDROID__)
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#else
#error "OS isn't supported"
#endif