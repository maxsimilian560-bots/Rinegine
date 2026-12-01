#pragma once
/**
 * @file
 * @brief Ранняя инициализация (constructor(101), EarlyInit).
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */
#include "other-include.hpp"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wglobal-constructors"
#endif
namespace Rinegine::Kernel {
  __attribute__((weak)) void EarlyInit();
}

namespace Rinegine::Kernel {
  __attribute__((constructor(101)))
    static void EarlyInitCall() {
    if (Rinegine::Kernel::EarlyInit != nullptr) {
      Rinegine::Kernel::EarlyInit();
    }
}

}
#if defined(__clang__)
#pragma clang diagnostic pop
#endif