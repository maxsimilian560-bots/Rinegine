#pragma once
// Compatibility shim for building the Rinegine WIP Kernel with GCC.
// The framework targets clang (see linux-wkernel.rgset) and uses a few
// clang-only type-trait builtins. This header is force-included (-include)
// by the test build scripts only; the framework sources are not modified.
#ifndef __clang__
#include <type_traits>
#ifndef __is_integral
#define __is_integral(T) (::std::is_integral<T>::value)
#endif
#endif
