#pragma once
/**
 * @file
 * @brief Various implementations (may be moved to utilities (util))
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



namespace Rinegine::Kernel::Impl {
  struct safe_view_impl {
#if __cplusplus >= 202600L 
    template <class Filter>
    static constexpr auto operator()(Filter value) {
      return value; // C++26 ranges-путь заменён (без std::views)
    }
#endif
  };
}