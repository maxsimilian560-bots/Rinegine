#pragma once
/**
 * @file
 * @brief Umbrella include for the kernel algorithm library
 * (Rinegine::Kernel::Algo).
 *
 * hash.hpp is self-contained and is included directly by util.hpp;
 * the remaining headers depend on Util (move/forward, type traits) and
 * are wired into the kernel chain after util.hpp.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#include "hash.hpp"
#include "copy.hpp"
#include "search.hpp"
#include "sort.hpp"