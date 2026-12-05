#pragma once
/**
 * @file
 * @brief Main implementations of the kernel module
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */


#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "kernel/kernel"
namespace Rinegine {
  namespace Kernel {

    template <class type1, class type2> struct MapData;
    //* types
    template <class type> class Matrix;
    template <class type> class Array;
    //* vars
    extern uint8_t RG_D_W_L;

#ifndef RinegineLib
    int rg_main();
    int EntryPoint(int, char**, int (*)() = rg_main);    // [done]
#endif
    void init();                               // [done]

    namespace Lock {


      struct LogVars;
      extern LogVars _vars;
      bool s_rawmemtest(const char*);

      int s_memtest(const void*);

      size_t s_get_size(const void*);
      size_t s_get_typesize(const void*);


      void addl(Log::Types = Log::DEBUG, Rinegine::Kernel::String = "NULL", bool = 1,
        Rinegine::Kernel::String = "NULL", int = -1); // [done]
      void addl(Log::Types = Log::DEBUG, WString = L"NULL", bool = 1,
        WString = L"NULL", int = -1); // [done]

      template <class type> struct CountPointers;
    }

    int KeyIs(int, bool);      // [done]
    int KeyIsPress(int, bool); // [done]
    int TestKeyIs(int, bool);  // [done]


    void SetColorConsole(WORD); // [done,exp]

    // SetColorTCMD определён в src/debug.hpp (guard RG_SYS_WINDOWS);
    // здесь только объявление, чтобы не дублировать определение.
#ifdef RG_SYS_WINDOWS
    inline void SetColorTCMD(WORD col);
#endif


    bool isSubstringAt(const char&, const Rinegine::Kernel::String&);        // [done]
    bool isSubstringAt(const wchar_t&, const WString&);    // [done]
    bool isSubstringAt(const Rinegine::Kernel::String&, const Rinegine::Kernel::String&); // [done]
    bool isSubstringAt(const Rinegine::Kernel::String&,
      const WString&); // []
    void Open(Rinegine::Kernel::String);                   // [done]

    Rinegine::Kernel::String tolowstr(Rinegine::Kernel::String); // [done]

    //* decode
    char* itoa(int, int = 10, char* = nullptr);            // [done]

    Rinegine::Kernel::String itos(size_t, size_t = 10);                 // [done]
    WString itows(long long int, long long int = 10); // [done]
    WString itows(size_t, size_t = 10);               // [done]
    //*folder
    bool isDirectory(Rinegine::Kernel::String);        // [done]
    bool CreateFolder(Rinegine::Kernel::String);  // [done]
    bool RemoveFolder(Rinegine::Kernel::String);  // [done]
    bool RemoveFolder(WString);                   // [done]

    //*debug
    Rinegine::Kernel::String GetLastErrorString(DWORD); // [done]

    size_t s_get_typesize(void*);

    /**
     * @brief
     *
     * @brief Allocates memory to pages, wrapper over mmap
     * @param count
     *   The number of pages to allocate.
     *   Set on 1.
     * @param addr
     *   Suggested starting address for the mapping.
     *   Set on nullptr.
     * @param prot
     *   Memory protection flags for the mapped region .
     *   Set on PROT_READ | PROT_WRITE.
     * @param flags
     *   Controls the type and behavior of the mapping.
     *   Set on MAP_PRIVATE | MAP_ANONYMOUS.
     * @param fd
     *   File descriptor of the file to map.
     *   Set on -1.
     * @param offset
     *   Offset within the file where mapping starts.
     *   Set on 0 .
     * @return
     *    Returns a pointer to the page on success, or MAP_FAILED if allocation
     *    fails.
     */

     /**
      * @brief Deallocate the memory allocated by s_page
      *
      * @param addr
      * Address of the page that needs to be deallocate
      *
      * @param count
      * Count of page,
      *
      */


    char s_print(to_rrvalue(char*));

    char s_print(to_rrvalue(wchar_t*));

    char s_print(to_rrvalue(Rinegine::Kernel::String*));

    char s_print(to_rrvalue(WString*));

    char s_print(Rinegine::Kernel::String*);

    char s_print(WString*);

    template <class type> char s_print(type* in) {
      size_t temp_size = (size_t)Kernel::Lock::s_get_size(in);
      for (size_t i = 0; i < temp_size; i++) {
        if (i != temp_size - 1)
          rg_cout << in[i] << ", ";
        else
          rg_cout << in[i];
      }
      return '\0';
    }

    template <class ForwardIt, class Generator>
    void s_fill_func(ForwardIt first, ForwardIt last,
      Generator g) {
      for (; first != last; ++first)
        *first = g();
    }

    template <class ForwardIt, class Generator>
    void s_fill(ForwardIt first, ForwardIt last, Generator g) {
      for (; first != last; ++first)
        *first = g;
    }
    template <class type, class gen>
    void s_fill_func(type arr, int size, gen g) {
      for (int i = 0; i < size; i++) {
        arr[i] = g();
      }
    }
    template <class type, class gen>
    void s_fill(type arr, int size, gen g) {
      for (int i = 0; i < size; i++) {
        arr[i] = g;
      }
    }

    char* s_getraw(void* in);

    template <typename T> decltype(auto) s_move(T& obj) {
      return (T&&)obj;
    }


    template <class type>
    void s_resize(type*& in, to_rvalue(int) n_size) {
      if (n_size <= 0) {
        s_delete(in);
        return;
      }
      if (in == nullptr) {
        in = s_new<type>(n_size);
        return;
      }
      if (!s_memtest(in)) {
        RG_LOG_LOCK_ERROR("Memory Resize is failed, array is not RG type");
        return;
      }
      int size = s_get_size(in);
      if (size == n_size)
        return;
      type* temp = s_new<type>(n_size);
      for (int i = 0; i < Min(size, n_size); i++) {
        temp[i] = Util::move(in[i]);
      }
      s_delete<type>(in);
      in = temp;
    }


    uint64_t wstring_to_seed(const WString&);
    class RG_CRand {
      public:
      RG_CRand();
      RG_CRand(uint64_t);
      void init(uint64_t);
      bool is_init();
      uint64_t rand();
    };
    int set_seed();
    uint64_t RG_Rand();
    uint64_t Rand();
    double RandRange(double, double);

    template <class type> class RG_List {
      public:
      operator Array<type>& ();
      int size();
      RG_List(initializer_list<type>);
      type operator[](int i);
    };
    struct RG_ENCODE_TYPE;
    struct RG_ENCODE_VALUE;
    class RG_ENCODE {
      public:
      static bool is_init();
      static wchar_t get_size(Rinegine::Kernel::String);
      static int get_id(Rinegine::Kernel::String);
      static RG_ENCODE_VALUE get(Rinegine::Kernel::String);
    };

    // #ifdef RG_SYS_WINDOWS
    //     WString utf8_to_utf16(const Rinegine::Kernel::String& str);
    //     Rinegine::Kernel::String utf16_to_utf8(const WString& wstr);
    // #endif
    Rinegine::Kernel::String FileLoad(Rinegine::Kernel::String path);
    // WString WFileLoad(Rinegine::Kernel::String path);
    // WString WFileLoad(WString path);

    // template <class in_string>
    // String FileLoad(in_string path) {
    //   return AFileLoad(to_string(path));
    // }



    bool RG_IsFile(Rinegine::Kernel::String path);
    Rinegine::Kernel::String GetTypePath(Rinegine::Kernel::String path);
















































    Rinegine::Kernel::String RG_GetMainFolder();










    void RG_GetVersion(int& major, int& minor, int& patch, int& wip);
    void RG_GetVersion(int& major, int& minor, int& patch);

    // Canonical snake_case aliases (legacy spellings stay supported).
    // Единый стиль фронтенда: типы — PascalCase, функции/методы — snake_case.
    inline bool is_substring_at(const char& a, const String& b) { return isSubstringAt(a, b); }
    inline bool is_substring_at(const wchar_t& a, const WString& b) { return isSubstringAt(a, b); }
    inline bool is_substring_at(const String& a, const String& b) { return isSubstringAt(a, b); }
    inline bool is_substring_at(const String& a, const WString& b) { return isSubstringAt(a, b); }
    inline String to_lower_str(String str) { return tolowstr(str); }
    inline bool is_directory(String path) { return isDirectory(path); }
    inline bool is_directory(WString path) { return isDirectory(path); }
    inline bool create_folder(String path) { return CreateFolder(path); }
    inline bool create_folder(WString path) { return CreateFolder(path); }
    inline bool remove_folder(String path) { return RemoveFolder(path); }
    inline bool remove_folder(WString path) { return RemoveFolder(path); }
    inline String file_load(String path) { return FileLoad(path); }
    inline bool is_file(String path) { return RG_IsFile(path); }
    inline String get_type_path(String path) { return GetTypePath(path); }
    inline String get_last_error_string(DWORD err) { return GetLastErrorString(err); }
    inline int key_is(int key, bool sticky) { return KeyIs(key, sticky); }
    inline int key_is_press(int key, bool sticky) { return KeyIsPress(key, sticky); }
    inline int test_key_is(int key, bool sticky) { return TestKeyIs(key, sticky); }
    inline void set_color_console(WORD col) { SetColorConsole(col); }
    /// Оболочка над системным open (xdg-open и т.п.); запускает внешний
    /// процесс — в тестах проверяется только адрес (см. tests README).
    inline void open(String path) { Open(path); }
#ifdef RG_SYS_WINDOWS
    inline void open(WString path) { Open(path); }
#endif
    inline int run_program(ConfigRunProgram conf) { return RunProgram(conf); }








  };
} // namespace Rinegine
