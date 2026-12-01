#pragma once
/**
 * @file
 * @brief Implementation of folder handling
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



namespace Rinegine {
  namespace Kernel {
    template <class type> class Base_String;
    typedef Base_String<char> String;
    typedef Base_String<wchar_t> WString;
    bool isDirectory(Rinegine::Kernel::String path);
    bool isDirectory(WString path);
    bool CreateFolder(Rinegine::Kernel::String path);
    bool CreateFolder(WString path);
  }
}