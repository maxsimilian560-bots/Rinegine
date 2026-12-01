#pragma once
/**
 * @addtogroup Kernel
 * @{
 */

/**
 * @file
 * @brief Central kernel file
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */


#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "kernel/kernel"

#include "predefine.hpp"
#include "general.hpp"
#include "setup.hpp"
#include "include.hpp"
#include "impl.hpp"
#include "util.hpp"
#include "format.hpp"
#include "console_stream.hpp"
#include "algo/set.hpp"
#include "typedef.hpp"
#include "char_traits.hpp"
#include "convert.hpp"

#include "folder.hpp"
#include "debug-reserve.hpp"
#include "debug.hpp"
#include "buffer.hpp"
#include "allocator.hpp"
#include "safe_allocator.hpp"
#include "logpost.hpp"
#include "array.hpp"
#include "string.hpp"
#include "list.hpp"
#include "vec.hpp"
#include "pointer.hpp"
#include "atomic.hpp"
#include "mutex.hpp"
#include "thread.hpp"
#include "stream.hpp"
#include "iostream.hpp"
#include "fstream.hpp"
#include "map.hpp"
#include "defined.hpp"
#include "main.hpp"
#include "kernel.hpp"
#include "console.hpp"
#include "files.hpp"
#include "meta/set.hpp"
#include "mod.hpp"
#include "matrix.hpp"

#include "other_define.hpp"
// #include "interPoint.hpp"

/** @} */