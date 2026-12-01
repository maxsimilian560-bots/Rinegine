#pragma once
/**
 * @file
 * @brief External dependencies for the kernel module
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */


#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "kernel/include"

// C-библиотека (глобальный namespace, не std C++) и базовые заголовки.
// C++ std-заголовки (iostream/atomic/mutex/thread/functional/format/
// filesystem/fstream/chrono/string-и-т.п.) заменены собственными
// реализациями ядра; <string> оставлен для interop-тестов.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <new>
#include <initializer_list>
#include <malloc.h>
#include <string>

#if defined(RG_SYS_LINUX)
#include <sys/mman.h>     //POSIX
#include <unistd.h>       //POSIX
#include <errno.h>        //POSIX
#include <iconv.h>        //POSIX
#include <linux/limits.h> //Linux/Android
#include <sys/stat.h>     //POSIX
#include <dirent.h>       //POSIX
#include <dlfcn.h>        //POSIX
#include <cxxabi.h>
#elif defined(RG_SYS_WINDOWS)
#include <windows.h>
#include <psapi.h>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#define getcwd _getcwd
#else
#error "Unsupported OS"
#endif
