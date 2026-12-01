#pragma once
/**
 * @file
 * @brief Реализация CreateFolder (работа с каталогами).
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */


#include <sys/stat.h>

namespace Rinegine {
namespace {
  inline bool dir_exists(const char* p) {
    struct ::stat st;
    return ::stat(p, &st) == 0 && S_ISDIR(st.st_mode);
  }
  inline bool make_dir(const char* p) {
#ifdef RG_SYS_WINDOWS
    return ::_mkdir(p) == 0;
#else
    return ::mkdir(p, 0755) == 0;
#endif
  }
  inline Kernel::String WToUtf8(const Kernel::WString& w) {
    Kernel::String out;
    for (size_t i = 0; i < w.size(); ++i) {
      uint32_t cp = static_cast<uint32_t>(w[i]);
      if (cp < 0x80) out += static_cast<char>(cp);
      else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
      else if (cp < 0x10000) { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
      else { out += static_cast<char>(0xF0 | (cp >> 18)); out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
    }
    return out;
  }
}
bool Kernel::isDirectory(Rinegine::Kernel::String path) {
  return dir_exists(path.c_str());
}
bool Kernel::isDirectory(WString path) {
  return dir_exists(WToUtf8(path).c_str());
}
bool Kernel::CreateFolder(Rinegine::Kernel::String path) {
  if (!isDirectory(path)) return make_dir(path.c_str());
  return true;
}
bool Kernel::CreateFolder(WString path) {
  Kernel::String p = WToUtf8(path);
  if (!isDirectory(p)) return make_dir(p.c_str());
  return true;
}
}