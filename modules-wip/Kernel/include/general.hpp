#pragma once
/**
 * @file
 * @brief Implementation of core definitions (to be removed in 0.4.0)
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */




 /**
  * @typedef uint
  * @brief Unsigned integer alias for `unsigned int`.
  *
  * Provided for convenience and shorter syntax.
  *
  * @ingroup config
  */
typedef unsigned int uint;
/**
 * @def RG_x86
 * @brief Specifically indicates x86 (32-bit) CPU architecture.
 *
 * Only defined if `_M_IX86` is set (MSVC or compatible).
 *
 * @ingroup platform
 */
#ifdef _M_IX86
#define RG_x86
#endif

#ifndef UINT_MAX
 /**
  * @def UINT_MAX
  * @brief Maximum value for an unsigned int (2^32 - 1).
  *
  * Defined if not already provided by standard headers.
  *
  * @ingroup config
  */
#define UINT_MAX 4294967295
#endif
namespace Rinegine::Kernel {
  /**
   * @brief Returns the smaller of two values (constexpr).
   *Replacement of the legacy min macro/function.*
   * @ingroup config
   */
  template <typename T>
  [[nodiscard]] inline constexpr const T& Min(const T& a, const T& b) noexcept {
    return (a < b) ? a : b;
  }

  /**
   * @brief Returns the larger of two values (constexpr).
   * Replacement of the legacy max macro/function.
   * @ingroup config
   */
  template <typename T>
  [[nodiscard]] inline constexpr const T& Max(const T& a, const T& b) noexcept {
    return (a > b) ? a : b;
  }
} // namespace Rinegine::Kernel

/**
 * @def RG_FOR_CYCLEi(count)
 * @brief Loops from `i = 0` to `i < count`.
 * @param count Loop boundary (exclusive).
 * @ingroup loops
 */
#define RG_FOR_CYCLEi(count) for (size_t i = 0; i < count; i++)

 /**
  * @def RG_FOR_CYCLEj(count)
  * @brief Loops from `j = 0` to `j < count`.
  * @param count Loop boundary (exclusive).
  * @ingroup loops
  */
#define RG_FOR_CYCLEj(count) for (size_t j = 0; j < count; j++)

  /**
   * @def RG_FOR_CYCLEk(count)
   * @brief Loops from `k = 0` to `k < count`.
   * @param count Loop boundary (exclusive).
   * @ingroup loops
   */
#define RG_FOR_CYCLEk(count) for (size_t k = 0; k < count; k++)

   /**
    * @def RG_FOR_CYCLEx(count)
    * @brief Loops from `x = 0` to `x < count`.
    * @param count Loop boundary (exclusive).
    * @ingroup loops
    */
#define RG_FOR_CYCLEx(count) for (size_t x = 0; x < count; x++)

    /**
     * @def RG_FOR_CYCLEy(count)
     * @brief Loops from `y = 0` to `y < count`.
     * @param count Loop boundary (exclusive).
     * @ingroup loops
     */
#define RG_FOR_CYCLEy(count) for (size_t y = 0; y < count; y++)

     /**
      * @def RG_FOR_CYCLEz(count)
      * @brief Loops from `z = 0` to `z < count`.
      * @param count Loop boundary (exclusive).
      * @ingroup loops
      */
#define RG_FOR_CYCLEz(count) for (size_t z = 0; z < count; z++)

      /**
       * @def RG_FOR_CYCLEty(type, name, count)
       * @brief Generic forward loop with custom type and variable name.
       * @param type Type of the loop variable (e.g., `size_t`, `int`).
       * @param name Name of the loop variable.
       * @param count Loop boundary (exclusive).
       * @ingroup loops
       */
#define RG_FOR_CYCLEty(type, name, count)                                      \
  for (type name = 0; name < count; name++)

       /**
        * @def RG_FOR_CYCLE(name, count)
        * @brief Forward loop with custom variable name (size_t).
        * @param name Variable name (e.g., `idx`).
        * @param count Loop boundary (exclusive).
        * @ingroup loops
        */
#define RG_FOR_CYCLE(name, count) for (size_t name = 0; name < count; name++)

        /**
         * @def RG_FOR_CYCLErev(name, count)
         * @brief Reverse loop from `name = count` down to `0` (inclusive).
         * @param name Variable name.
         * @param count Starting value (inclusive).
         * @warning Includes `0` in iteration.
         * @ingroup loops
         */
#define RG_FOR_CYCLErev(name, count) for (size_t name = count; name-- > 0;)

         /**
          * @def RG_RevFOR_CYCLEi(count)
          * @brief Reverse loop with `i` from `count` to `0`.
          * @param count Starting index.
          * @ingroup loops
          */
#define RG_RevFOR_CYCLEi(count) for (size_t i = count; i-- > 0;)

          /**
           * @def RG_RevFOR_CYCLEj(count)
           * @brief Reverse loop with `j` from `count` to `0`.
           * @param count Starting index.
           * @ingroup loops
           */
#define RG_RevFOR_CYCLEj(count) for (size_t j = count; j-- > 0;)

           /**
            * @def RG_RevFOR_CYCLEk(count)
            * @brief Reverse loop with `k` from `count` to `0`.
            * @param count Starting index.
            * @ingroup loops
            */
#define RG_RevFOR_CYCLEk(count) for (size_t k = count; k-- > 0;)

            /**
             * @def RG_RevFOR_CYCLEx(count)
             * @brief Reverse loop with `x` from `count` to `0`.
             * @param count Starting index.
             * @ingroup loops
             */
#define RG_RevFOR_CYCLEx(count) for (size_t x = count; x-- > 0;)

             /**
              * @def RG_RevFOR_CYCLEy(count)
              * @brief Reverse loop with `y` from `count` to `0`.
              * @param count Starting index.
              * @ingroup loops
              */
#define RG_RevFOR_CYCLEy(count) for (size_t y = count; y-- > 0;)

              /**
               * @def RG_RevFOR_CYCLEz(count)
               * @brief Reverse loop with `z` from `count` to `0`.
               * @param count Starting index.
               * @ingroup loops
               */
#define RG_RevFOR_CYCLEz(count) for (size_t z = count; z-- > 0;)

               /**
                * @def RG_RevFOR_CYCLE(type, name, count)
                * @brief Generic reverse loop with custom type and name.
                * @param type Type of the variable.
                * @param name Variable name.
                * @param count Starting value (inclusive).
                * @ingroup loops
                */
#define RG_RevFOR_CYCLE(type, name, count)                                     \
  for (type name = count; name-- > 0;)


    /**
     * @def rg_cout
     * @brief Regular output stream (`(Rinegine::Kernel::g_cout)`) in non-Unicode mode.
     *
     * The kernel offers three output paths; pick one per use case:
     * - `rg_cout` ((Rinegine::Kernel::g_cout)): buffered C++ stream, best for general
     *   formatted output and `operator<<` chaining. Flush before mixing
     *   with the raw paths below.
     * - `Console::Write` / `Console::WriteLine`: unbuffered writes through
     *   IOstream, best for console UI and color control.
     * - `IOstream::stdout_stream()`: raw Stream interface, best when you
     *   need Stream semantics (flags, seek/tell on files, custom backends).
     * @ingroup config
     */
#define rg_cout (Rinegine::Kernel::g_cout)


      /**
       * @def rg_cin
       * @brief Regular input stream (`(Rinegine::Kernel::g_cin)`).
       * @ingroup config
       */
#define rg_cin (Rinegine::Kernel::g_cin)




          /**
           * @def RG_L
           * @brief Empty macro; no prefix needed for narrow strings.
           * @ingroup config
           */
#define RG_L
#define RG_Lc




           /**
            * @def elif
            * @brief Alternative spelling for `else if`.
            * @ingroup config
            */
#define elif else if

#define to_rvalue(type) const type &

#define to_rrvalue(type) const type



            //              * @def RG_GLOBAL_ARRAY_PUSH_RESERVE_PREDER
            //              * @brief Default reserve size for dynamic arrays (e.g., in vector growth).
            //              * @value 16
            //              * @ingroup config
            //              */




                         /**
                          * @def RG_ERROR_STRING
                          * @brief Default error Rinegine::Kernel::String placeholder.
                          * @ingroup config
                          */
#define RG_ERROR_STRING "E6filenofound"

                          /**
                           * @def RG_ERROR_WSTRING
                           * @brief Default wide error Rinegine::Kernel::String placeholder.
                           * @ingroup unicode
                           */
#define RG_ERROR_WSTRING L"E6filenofound"






namespace Rinegine::Kernel {
  /**
   * @brief Debug counters for the RG_COUNT macros (class statics instead
   * of the legacy global counter variables).
   * @ingroup debug
   */
  struct DebugCount {
    static inline uint Temp = 0;    ///< RG_COUNT counter
    static inline int TempDeb = 0;  ///< RG_COUNT_DEB counter
  };
} // namespace Rinegine::Kernel


/**
 * @def RG_COUNT
 * @brief Prints current counter, file, and line number.
 * @ingroup debug
 * @par Example:
 * @code
 * RG_COUNT;
 * @endcode
 */
#define RG_COUNT                                                               \
  rg_cout << (Rinegine::Kernel::DebugCount::Temp++) << ", " << __FILE__ << ":" << __LINE__ \
          << Rinegine::Kernel::endl

 /**
  * @def RG_COUNT_CLEAR
  * @brief Resets the RG_COUNT counter to zero.
  * @ingroup debug
  */
#define RG_COUNT_CLEAR Rinegine::Kernel::DebugCount::Temp = 0

  /**


/**
 * @def RG_COUNT_DEB
 * @brief Logs debug message with counter and line number using `RG_LOG_LOCK_DEBUG`.
 * @ingroup debug
 */
#define RG_COUNT_DEB                                                           \
  RG_LOG_LOCK_DEBUG(to_string(Rinegine::Kernel::DebugCount::TempDeb++) +       \
                    ", line: " + to_string(__LINE__))

 /**
  * @def RG_COUNT_DEB_CLEAR
  * @brief Resets the debug counter.
  * @ingroup debug
  */
#define RG_COUNT_DEB_CLEAR Rinegine::Kernel::DebugCount::TempDeb = 0






  // Макросы журналирования RG_LOG_* (вариативные, через GET_MACRO).





































// GET_MACRO: выбор варианта макроса по числу аргументов.
#define GET_MACRO(_1, _2, NAME, ...) NAME

#define RG_LOG_FATAL(...)                                                      \
  GET_MACRO(__VA_ARGS__, RG_LOG_FATAL_2, RG_LOG_FATAL_1)(__VA_ARGS__)

#define RG_LOG_CRITICAL(...)                                                   \
  GET_MACRO(__VA_ARGS__, RG_LOG_FATAL_2, RG_LOG_FATAL_1)(__VA_ARGS__) 

#define RG_LOG_FATAL_2(__msg, ...)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::CRITICAL,  __VA_ARGS__,   \
                                __FILE__, __LINE__)

#define RG_LOG_FATAL_1(__msg)                                                  \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::CRITICAL,  true,          \
                                __FILE__, __LINE__)
#ifndef RGLOCK_DEBUG
#define RG_LOG_LOCK_FATAL(...)                                                 \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_FATAL_2, RG_LOG_LOCK_FATAL_1)(__VA_ARGS__)

#define RG_LOG_LOCK_CRITICAL(...)                                              \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_FATAL_2, RG_LOG_LOCK_FATAL_1)(__VA_ARGS__)

#define RG_LOG_LOCK_FATAL_2(__msg, ...)                                        \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::CRITICAL,  __VA_ARGS__,   \
                                RG_HERE_FILE_NAME, -1)

#define RG_LOG_LOCK_FATAL_1(__msg)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::CRITICAL,  true,          \
                                RG_HERE_FILE_NAME, -1)

#else
#define RG_LOG_LOCK_FATAL(...)                                                 \
  GET_MACRO(__VA_ARGS__, RG_LOG_FATAL_2, RG_LOG_FATAL_1)(__VA_ARGS__)

#define RG_LOG_LOCK_CRITICAL(...)                                              \
  GET_MACRO(__VA_ARGS__, RG_LOG_FATAL_2, RG_LOG_FATAL_1)(__VA_ARGS__)

#define RG_LOG_LOCK_FATAL_2(__msg, ...)                                        \
  Rinegine::Kernel::Debug::addl(__msg, Rinegine::Log::CRITICAL,  __VA_ARGS__,   \
                                __FILE__, __LINE__)

#define RG_LOG_LOCK_FATAL_1(__msg)                                             \
  Rinegine::Kernel::Debug::addl(__msg, Rinegine::Log::CRITICAL,  true,          \
                                __FILE__, __LINE__)
#endif


#ifdef RG_DEBUG
/**
 * @def GET_MACRO(_1, _2, NAME, ...)
 * @brief Helper macro for function overloading based on number of arguments.
 * @internal Used by logging macros to select 1-arg or 2-arg version.
 * @ingroup logging
 */

 /**
  * @def RG_LOG_DEBUG(...)
  * @brief Logs a debug message. Accepts 1 or 2 arguments.
  * @param __msg Message Rinegine::Kernel::String.
  * @param ... Optional additional arguments (formatted).
  * @ingroup logging
  */
#define RG_LOG_DEBUG(...)                                                      \
  GET_MACRO(__VA_ARGS__, RG_LOG_DEBUG_2, RG_LOG_DEBUG_1)(__VA_ARGS__)

  /**
   * @def RG_LOG_INFO(...)
   * @brief Logs an info message.
   * @ingroup logging
   */
#define RG_LOG_INFO(...)                                                       \
  GET_MACRO(__VA_ARGS__, RG_LOG_INFO_2, RG_LOG_INFO_1)(__VA_ARGS__)

   /**
    * @def RG_LOG_WARN(...) / RG_LOG_WARNING(...)
    * @brief Logs a warning message. Synonyms.
    * @ingroup logging
    */
#define RG_LOG_WARN(...)                                                       \
  GET_MACRO(__VA_ARGS__, RG_LOG_WARN_2, RG_LOG_WARN_1)(__VA_ARGS__)
#define RG_LOG_WARNING(...)                                                    \
  GET_MACRO(__VA_ARGS__, RG_LOG_WARN_2, RG_LOG_WARN_1)(__VA_ARGS__)

    /**
     * @def RG_LOG_ERROR(...)
     * @brief Logs an error message.
     * @ingroup logging
     */
#define RG_LOG_ERROR(...)                                                      \
  GET_MACRO(__VA_ARGS__, RG_LOG_ERROR_2, RG_LOG_ERROR_1)(__VA_ARGS__)

     /**
      * @def RG_LOG_FATAL(...) / RG_LOG_CRITICAL(...)
      * @brief Logs a critical/fatal message.
      * @ingroup logging
      */

      /**
       * @def RG_LOG_MEM(...)
       * @brief Logs memory-related event.
       * @ingroup logging
       */
#define RG_LOG_MEM(...)                                                        \
  GET_MACRO(__VA_ARGS__, RG_LOG_MEM_2, RG_LOG_MEM_1)(__VA_ARGS__)


       /**
        * @def RG_LOG_DEBUG_2(__msg, ...)
        * @brief 2-argument debug log with formatting.
        * @ingroup logging
        */
#define RG_LOG_DEBUG_2(__msg, ...)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::DEBUG,  __VA_ARGS__,      \
                                __FILE__, __LINE__)
#define RG_LOG_INFO_2(__msg, ...)                                              \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::INFO,  __VA_ARGS__,       \
                                __FILE__, __LINE__)
#define RG_LOG_WARN_2(__msg, ...)                                              \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::WARNING,  __VA_ARGS__,    \
                                __FILE__, __LINE__)
#define RG_LOG_ERROR_2(__msg, ...)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::ERR,  __VA_ARGS__,        \
                                __FILE__, __LINE__)
#define RG_LOG_MEM_2(__msg, ...)                                               \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::MEM,  __VA_ARGS__,        \
                                __FILE__, __LINE__)

#define RG_LOG_DEBUG_1(__msg)                                                  \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::DEBUG,  true, __FILE__,   \
                                __LINE__)
#define RG_LOG_INFO_1(__msg)                                                   \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::INFO,  true, __FILE__,    \
                                __LINE__)
#define RG_LOG_WARN_1(__msg)                                                   \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::WARNING,  true, __FILE__, \
                                __LINE__)
#define RG_LOG_ERROR_1(__msg)                                                  \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::ERR,  true, __FILE__,     \
                                __LINE__)
#define RG_LOG_MEM_1(__msg)                                                    \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::MEM,  true, __FILE__,     \
                                __LINE__)

#ifndef RGLOCK_DEBUG

#define RG_LOG_LOCK_DEBUG(...)                                                 \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_DEBUG_2, RG_LOG_LOCK_DEBUG_1)(__VA_ARGS__)
#define RG_LOG_LOCK_INFO(...)                                                  \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_INFO_2, RG_LOG_LOCK_INFO_1)(__VA_ARGS__)
#define RG_LOG_LOCK_WARN(...)                                                  \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_WARN_2, RG_LOG_LOCK_WARN_1)(__VA_ARGS__)
#define RG_LOG_LOCK_WARNING(...)                                               \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_WARN_2, RG_LOG_LOCK_WARN_1)(__VA_ARGS__)
#define RG_LOG_LOCK_ERROR(...)                                                 \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_ERROR_2, RG_LOG_LOCK_ERROR_1)(__VA_ARGS__)
#define RG_LOG_LOCK_MEM(...)                                                   \
  GET_MACRO(__VA_ARGS__, RG_LOG_LOCK_MEM_2, RG_LOG_LOCK_MEM_1)(__VA_ARGS__)

#define RG_LOG_LOCK_DEBUG_2(__msg, ...)                                        \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::DEBUG,  __VA_ARGS__,      \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_INFO_2(__msg, ...)                                         \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::INFO,  __VA_ARGS__,       \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_WARN_2(__msg, ...)                                         \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::WARNING,  __VA_ARGS__,    \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_ERROR_2(__msg, ...)                                        \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::ERR,  __VA_ARGS__,        \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_MEM_2(__msg, ...)                                          \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::MEM,  __VA_ARGS__,        \
                                RG_HERE_FILE_NAME, -1)

#define RG_LOG_LOCK_DEBUG_1(__msg)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::DEBUG,  true,             \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_INFO_1(__msg)                                              \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::INFO,  true,              \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_WARN_1(__msg)                                              \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::WARNING,  true,           \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_ERROR_1(__msg)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::ERR,  true,               \
                                RG_HERE_FILE_NAME, -1)
#define RG_LOG_LOCK_MEM_1(__msg)                                               \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::MEM,  true,               \
                                RG_HERE_FILE_NAME, -1)
#else
#define RG_LOG_LOCK_DEBUG(...)                                                 \
  GET_MACRO(__VA_ARGS__, RG_LOG_DEBUG_2, RG_LOG_DEBUG_1)(__VA_ARGS__)
#define RG_LOG_LOCK_INFO(...)                                                  \
  GET_MACRO(__VA_ARGS__, RG_LOG_INFO_2, RG_LOG_INFO_1)(__VA_ARGS__)
#define RG_LOG_LOCK_WARN(...)                                                  \
  GET_MACRO(__VA_ARGS__, RG_LOG_WARN_2, RG_LOG_WARN_1)(__VA_ARGS__)
#define RG_LOG_LOCK_WARNING(...)                                               \
  GET_MACRO(__VA_ARGS__, RG_LOG_WARN_2, RG_LOG_WARN_1)(__VA_ARGS__)
#define RG_LOG_LOCK_ERROR(...)                                                 \
  GET_MACRO(__VA_ARGS__, RG_LOG_ERROR_2, RG_LOG_ERROR_1)(__VA_ARGS__)
#define RG_LOG_LOCK_MEM(...)                                                   \
  GET_MACRO(__VA_ARGS__, RG_LOG_MEM_2, RG_LOG_MEM_1)(__VA_ARGS__)

#define RG_LOG_LOCK_DEBUG_2(__msg, ...)                                        \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::DEBUG,  __VA_ARGS__,      \
                                __FILE__, __LINE__)
#define RG_LOG_LOCK_INFO_2(__msg, ...)                                         \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::INFO,  __VA_ARGS__,       \
                                __FILE__, __LINE__)
#define RG_LOG_LOCK_WARN_2(__msg, ...)                                         \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::WARNING,  __VA_ARGS__,    \
                                __FILE__, __LINE__)
#define RG_LOG_LOCK_ERROR_2(__msg, ...)                                        \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::ERR,  __VA_ARGS__,        \
                                __FILE__, __LINE__)
#define RG_LOG_LOCK_MEM_2(__msg, ...)                                          \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::MEM,  __VA_ARGS__,        \
                                __FILE__, __LINE__)

#define RG_LOG_LOCK_DEBUG_1(__msg)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::DEBUG,  true, __FILE__,   \
                                __LINE__)
#define RG_LOG_LOCK_INFO_1(__msg)                                              \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::INFO,  true, __FILE__,    \
                                __LINE__)
#define RG_LOG_LOCK_WARN_1(__msg)                                              \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::WARNING,  true, __FILE__, \
                                __LINE__)
#define RG_LOG_LOCK_ERROR_1(__msg)                                             \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::ERR,  true, __FILE__,     \
                                __LINE__)
#define RG_LOG_LOCK_MEM_1(__msg)                                               \
  Rinegine::Kernel::Debug::addl(__msg,Rinegine::Log::MEM,  true, __FILE__,     \
                                __LINE__)
#endif
#else

#define RG_LOG_DEBUG(...){}
#define RG_LOG_INFO(...){}
#define RG_LOG_WARN(...){}
#define RG_LOG_WARNING(...){}
#define RG_LOG_ERROR(...){}
#define RG_LOG_MEM(...){}
#define RG_LOG_LOCK_DEBUG(...){}
#define RG_LOG_LOCK_INFO(...){}
#define RG_LOG_LOCK_WARN(...){}
#define RG_LOG_LOCK_WARNING(...){}
#define RG_LOG_LOCK_ERROR(...){}
#define RG_LOG_LOCK_MEM(...){}
#endif


namespace Rinegine {
  typedef unsigned char BYTE;
  typedef BYTE byte;
}

namespace Rinegine {
  namespace Kernel {


    namespace Flags {
      template <class T1, class T2>
      concept FlagTypeCompatible = requires(T1 val, T2 flag) {
        { val |= static_cast<T1>(flag) };
        { val &= ~static_cast<T1>(flag) };
        { (val & static_cast<T1>(flag)) != 0 };
      };
      // [2 args]
      template <class T1, class T2>
        requires FlagTypeCompatible<T1, T2>
      constexpr void set(T1& val, T2 flag) { val |= static_cast<T1>(flag); }

      template <class T1, class T2>
        requires FlagTypeCompatible<T1, T2>
      constexpr bool has(T1 val, T2 flag) { return (val & static_cast<T1>(flag)) != 0; }

      template <class T1, class T2>
        requires FlagTypeCompatible<T1, T2>
      constexpr void clear(T1& val, T2 flag) { val &= ~static_cast<T1>(flag); }
    }




  }
}