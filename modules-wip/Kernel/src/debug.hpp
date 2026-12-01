#pragma once
/**
 * @file
 * @brief Реализация Debug (логирование, уровни, файл лога).
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



#ifdef RGLOCK_DEBUG
#define RGLOCK_DEBUG_INLINE __FILE__, __LINE__
#else
#define RGLOCK_DEBUG_INLINE RG_HERE_FILE_NAME, -1
#endif

constexpr const char* const RG_TYPE_DEBUG_STRING[]{ RG_L "Critical Error", RG_L "Error",
                                       RG_L "Warning",        RG_L "Info",
                                       RG_L "Debug",          RG_L "Memory" };

namespace Rinegine::Kernel {
#ifdef RG_SYS_WINDOWS
  inline void SetColorTCMD(WORD col) { // [done,exp]
    static HANDLE HandleMainConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(HandleMainConsole, col);
  }







#endif
  uint8_t Debug::Log_Level = 4;
  struct Debug::DebugVars {
    Kernel::Stream debug;
    String path;
    String textErr;
    String Buffer;
    String BufferFile;
    bool INIT = false, ENDINIT = false, PREINIT = false, OPEN_SHELL = 1;
    bool noclose;
    Log::Types oldType;
    ~DebugVars() = default;
  };
  inline Debug::DebugVars& Debug::DebugVars_safe_get() {
    static DebugVars instance;
    return instance;
  }


  Debug::Debug() { init("Logs"); }
  Debug::Debug(String pat) { init(pat); }
  // init
  void Debug::init() {

    if (DebugVars_safe_get().INIT)
      return;
    init(RG_L "Logs");
  }
  void Debug::init(String pat) {
    if (DebugVars_safe_get().INIT)
      return;
    DebugVars_safe_get().INIT = true;
    DebugVars_safe_get().Buffer.reserve(256);
    DebugVars_safe_get().BufferFile.reserve(256);
    String pathFol = Main::Folder + pat;
    if (!CreateFolder(pathFol)) {

      RG_LOG_WARNING("Log folder missing, folder creation error");
      pathFol.clear();
    };
    SysTime::update();
    DebugVars_safe_get().path = pathFol;
    if (!pathFol.empty()) {
      if (((pathFol[pathFol.size() - 1] != '\\') &&
        (pathFol[pathFol.size() - 1] != '/'))) {
        DebugVars_safe_get().path += RG_L "/";
      }
    }
    DebugVars_safe_get().path +=
      RG_L "log_" + SysTime::Year() + RG_L "-" + SysTime::Month() + RG_L "-" +
      SysTime::Day() + RG_L "_" + SysTime::Hour() + RG_L "-" +
      SysTime::Minute() + RG_L "-" + SysTime::Second() + RG_L ".txt";



    RG_LOG_LOCK_INFO("Log path: " + (DebugVars_safe_get().path));



  }

  void Debug::open_log_after_error(bool i) {
    DebugVars_safe_get().OPEN_SHELL = i;
  }
  void Debug::open_shell(bool i) { DebugVars_safe_get().OPEN_SHELL = i; }

  String Debug::log_path() { return DebugVars_safe_get().path; }

  void Debug::update() {
    if (DebugVars_safe_get().textErr.empty())
      return;
    if (!DebugVars_safe_get().INIT)
      init();
    DebugVars_safe_get().debug = Kernel::File::open(DebugVars_safe_get().path.c_str(), Kernel::File::FLAG::WRITE | Kernel::File::FLAG::CREATE | Kernel::File::FLAG::APPEND);
    if (Kernel::Flags::has(DebugVars_safe_get().debug.flags, Kernel::STREAM_ERROR)) {

      RG_LOG_LOCK_WARNING("Error opening log file");
      return;
    }

    Kernel::File::write_raw(DebugVars_safe_get().debug.handle, DebugVars_safe_get().textErr.c_str(), DebugVars_safe_get().textErr.size());
    Kernel::File::close(DebugVars_safe_get().debug.handle);
    DebugVars_safe_get().textErr.clear();
  }

  void Debug::stop() {
    if (!DebugVars_safe_get().INIT)
      init();
    if (DebugVars_safe_get().OPEN_SHELL) {

      RG_LOG_LOCK_INFO("Open: " + (DebugVars_safe_get().path));
      update();
      Open(DebugVars_safe_get().path);
    }
    else
      update();
    throw(Error::RG_OWN_ERROR);
    __builtin_unreachable();
  }

  void Debug::no_close() { DebugVars_safe_get().noclose = 1; }

  Debug::~Debug() {


    RG_LOG_LOCK_DEBUG("Debug was destructed");
    if (DebugVars_safe_get().textErr.size() > 0)
      update();
  }




  void Debug::add(const Rinegine::Kernel::String& tex = DebugVars_safe_get().Buffer, Log::Types type = Log::INFO, [[maybe_unused]] bool print = 0, const Rinegine::Kernel::String& file = "nofile", int line = -1) {
    if (!RINEGINE_IS_INIT) {
      throw "Rinegine isn't init\n";
    }
    if (type > Log_Level)
      return;
    String text;
    if (DebugVars_safe_get().oldType != type)
      text += '\n';
    DebugVars_safe_get().oldType = type;

    SysTime::update();
    text += "[ " + SysTime::Hour() + ":" + SysTime::Minute() + ":" + SysTime::Second() + "." + SysTime::Milliseconds() + " | " + file + (((line >= 0) ? (line >= 0 ? (Rinegine::Kernel::String(":") + Kernel::to_string(line)) : "") : "")) + " ] " + RG_TYPE_DEBUG_STRING[type] + "\n\t" + tex;

#ifdef RG_DEBUG
    if (print) {
#ifdef RG_SYS_WINDOWS
      // Цвета Windows задаются кодами SetColorTCMD (аналог Linux ANSI).
      if (type == Log::CRITICAL)
        SetColorTCMD(0x5);
      if (type == Log::ERR)
        SetColorTCMD(0x4);
      if (type == Log::WARNING)
        SetColorTCMD(0xe);
      if (type == Log::INFO)
        SetColorTCMD(0x8);
      if (type == Log::DEBUG)
        SetColorTCMD(0xf);
      if (type == Log::MEM)
        SetColorTCMD(0xf);
#elif defined(RG_SYS_LINUX)
      if (type == Log::CRITICAL) {
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_BACKGROUND);
      }
      if (type == Log::ERR)
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_TEXT);
      if (type == Log::WARNING)
        SetColorConsole(CONSOLE_COLOR::C_YELLOW + CONSOLE_COLOR::C_TEXT);
      if (type == Log::INFO)
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
      if (type == Log::DEBUG)
        SetColorConsole(CONSOLE_COLOR::C_BRIGHT + CONSOLE_COLOR::C_BLACK +
          CONSOLE_COLOR::C_TEXT);
      if (type == Log::MEM)
        SetColorConsole(CONSOLE_COLOR::C_BLUE + CONSOLE_COLOR::C_TEXT);
#endif
      rg_cout << text;
#ifdef RG_SYS_WINDOWS
      SetColorTCMD(7);
#else
      SetColorConsole(0);
#endif
    }
#endif

#ifdef RG_DEBUG_ALWAYS_UPDATE
    Debug::update();
#endif
    if (type == Log::CRITICAL && !DebugVars_safe_get().noclose) {
      Debug::stop();
      __builtin_unreachable();
    }
  }


  inline thread_local int g_debug_recursion_depth = 0;

  struct DebugRecursionGuard {
    bool active = false;
    DebugRecursionGuard() {
      if (g_debug_recursion_depth == 0) {
        g_debug_recursion_depth++;
        active = true;
      }
    }
    ~DebugRecursionGuard() {
      if (active) {
        g_debug_recursion_depth--;
      }
    }
    explicit operator bool() const { return active; }
  };

  void Debug::addl(const Rinegine::Kernel::String& text, Log::Types type, bool print,
    const Rinegine::Kernel::String& file, int line) {
    if (g_debug_recursion_depth > 0) {
      if (type == Log::CRITICAL) {
#if defined(RG_SYS_LINUX)
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_BACKGROUND);
#endif
        rg_cout << "\n[CRITICAL ERROR] " << text.c_str() << "\n";
#if defined(RG_SYS_LINUX)
        SetColorConsole(0);
#endif
        Debug::stop();
      }
      return;
    }
    DebugRecursionGuard guard;
    if (Rinegine::Kernel::Util::addressof(DebugVars_safe_get().Buffer) == Rinegine::Kernel::Util::addressof(text)) {
      DebugVars_safe_get().Buffer+='\n';
    }
    else {
      DebugVars_safe_get().Buffer.reserve(text.size() + 2);
      DebugVars_safe_get().Buffer.resize(text.size() + 1);
      memcpy(DebugVars_safe_get().Buffer.data(), text.c_str(), text.size());
      *(DebugVars_safe_get().Buffer.end() - 1) = '\n';
      *(DebugVars_safe_get().Buffer.end()) = '\0';
    }
    add(DebugVars_safe_get().Buffer, type, print, file, line);
  }

  void Debug::add(const char* text, Log::Types type, bool print, const char* file, int line) {
    if (g_debug_recursion_depth > 0) {
      if (type == Log::CRITICAL) {
#if defined(RG_SYS_LINUX)
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_BACKGROUND);
#endif
        if (text) rg_cout << "\n[CRITICAL ERROR] " << text << "\n";
#if defined(RG_SYS_LINUX)
        SetColorConsole(0);
#endif
        Debug::stop();
      }
      return;
    }
    DebugRecursionGuard guard;
    if (text == nullptr) {
      DebugVars_safe_get().Buffer = "No text entered";
    }
    else {
      size_t len = strlen(text);
      DebugVars_safe_get().Buffer.reserve(len + 1);
      DebugVars_safe_get().Buffer.resize(len);
      memcpy(DebugVars_safe_get().Buffer.data(), text, len + 1);
    }
    if (file == nullptr) {
      DebugVars_safe_get().BufferFile = "nofile";
    }
    else {
      size_t len = strlen(file);
      DebugVars_safe_get().BufferFile.reserve(len + 1);
      DebugVars_safe_get().BufferFile.resize(len);
      memcpy(DebugVars_safe_get().BufferFile.data(), file, len + 1);
    }
    add(DebugVars_safe_get().Buffer, type, print, DebugVars_safe_get().BufferFile, line);
  }

  void Debug::addl(const char* text, Log::Types type, bool print, const char* file, int line) {
    if (g_debug_recursion_depth > 0) {
      if (type == Log::CRITICAL) {
#if defined(RG_SYS_LINUX)
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_BACKGROUND);
#endif
        if (text) rg_cout << "\n[CRITICAL ERROR] " << text << "\n";
#if defined(RG_SYS_LINUX)
        SetColorConsole(0);
#endif
        Debug::stop();
      }
      return;
    }
    DebugRecursionGuard guard;
    if (text == nullptr) {
      DebugVars_safe_get().Buffer = "No text entered\n";
    }
    else {
      size_t len = strlen(text);
      DebugVars_safe_get().Buffer.reserve(len + 2);
      DebugVars_safe_get().Buffer.resize(len + 1);
      memcpy(DebugVars_safe_get().Buffer.data(), text, len);
      *(DebugVars_safe_get().Buffer.end() - 1) = '\n';
      *(DebugVars_safe_get().Buffer.end()) = '\0';
    }
    if (file == nullptr) {
      DebugVars_safe_get().BufferFile = "nofile";
    }
    else {
      size_t len = strlen(file);
      DebugVars_safe_get().BufferFile.reserve(len + 1);
      DebugVars_safe_get().BufferFile.resize(len);
      memcpy(DebugVars_safe_get().BufferFile.data(), file, len + 1);
    }
    add(DebugVars_safe_get().Buffer, type, print, DebugVars_safe_get().BufferFile, line);
  }
  void Debug::add(StdStringViewLike text, Log::Types type, bool print, const char* file, int line) {
    if (g_debug_recursion_depth > 0) {
      if (type == Log::CRITICAL) {
#if defined(RG_SYS_LINUX)
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_BACKGROUND);
#endif
        if (!text._empty) rg_cout << "\n[CRITICAL ERROR] " << text._c_str << "\n";
#if defined(RG_SYS_LINUX)
        SetColorConsole(0);
#endif
        Debug::stop();
      }
      return;
    }
    DebugRecursionGuard guard;
    if (text._empty) {
      DebugVars_safe_get().Buffer = "No text entered";
    }
    else {
      DebugVars_safe_get().Buffer.reserve(text._size + 1);
      DebugVars_safe_get().Buffer.resize(text._size);
      memcpy(DebugVars_safe_get().Buffer.data(), text._c_str, text._size + 1);
    }
    if (file == nullptr) {
      DebugVars_safe_get().BufferFile = "nofile";
    }
    else {
      size_t len = strlen(file);
      DebugVars_safe_get().BufferFile.reserve(len + 1);
      DebugVars_safe_get().BufferFile.resize(len);
      memcpy(DebugVars_safe_get().BufferFile.data(), file, len + 1);
    }
    add(DebugVars_safe_get().Buffer, type, print, DebugVars_safe_get().BufferFile, line);
  }

  void Debug::addl(StdStringViewLike text, Log::Types type, bool print, const char* file, int line) {
    if (g_debug_recursion_depth > 0) {
      if (type == Log::CRITICAL) {
#if defined(RG_SYS_LINUX)
        SetColorConsole(CONSOLE_COLOR::C_WHITE + CONSOLE_COLOR::C_TEXT);
        SetColorConsole(CONSOLE_COLOR::C_RED + CONSOLE_COLOR::C_BACKGROUND);
#endif
        if (!text._empty) rg_cout << "\n[CRITICAL ERROR] " << text._c_str << "\n";
#if defined(RG_SYS_LINUX)
        SetColorConsole(0);
#endif
        Debug::stop();
      }
      return;
    }
    DebugRecursionGuard guard;
    if (text._empty) {
      DebugVars_safe_get().Buffer = "No text entered\n";
    }
    else {
      DebugVars_safe_get().Buffer.reserve(text._size + 2);
      DebugVars_safe_get().Buffer.resize(text._size + 1);
      memcpy(DebugVars_safe_get().Buffer.data(), text._c_str, text._size);
      *(DebugVars_safe_get().Buffer.end() - 1) = '\n';
      *(DebugVars_safe_get().Buffer.end()) = '\0';
    }
    if (file == nullptr) {
      DebugVars_safe_get().BufferFile = "nofile";
    }
    else {
      size_t len = strlen(file);
      DebugVars_safe_get().BufferFile.reserve(len + 1);
      DebugVars_safe_get().BufferFile.resize(len);
      memcpy(DebugVars_safe_get().BufferFile.data(), file, len + 1);
    }
    add(DebugVars_safe_get().Buffer, type, print, DebugVars_safe_get().BufferFile, line);
  }


#ifdef RG_SYS_WINDOWS
  String GetLastErrorString(DWORD errorCode) {
    if (errorCode == 0)
      return "Нет ошибки";

    LPWSTR buffer = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
      FORMAT_MESSAGE_IGNORE_INSERTS,
      nullptr, errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
      (LPWSTR)&buffer, 0, nullptr);

    const wchar_t* wresult = buffer ? buffer : L"Неизвестная ошибка";
    char mb[1024];
    int n = Converter::wide_char_to_multi_byte(CP_UTF8, 0,
      reinterpret_cast<const char16_t*>(wresult), -1, mb, sizeof(mb), nullptr, nullptr);
    if (buffer) LocalFree(buffer);
    return n > 0 ? String(mb) : String("Неизвестная ошибка");
  }
#else
  String GetLastErrorString(DWORD errorCode) {
    if (errorCode == 0)
      return "No error";

    char buffer[1024];
    strerror_r((int)errorCode, buffer, sizeof(buffer));
    return Rinegine::Kernel::String(buffer);
  }
#endif

} // namespace Rinegine
