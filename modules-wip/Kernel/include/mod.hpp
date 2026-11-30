#pragma once
/**
 * @file
 * @brief Mod system: dynamic library loading driven by Meta configs.
 *
 * Loads shared libraries the way the 0.2.x addon system loaded DLLs,
 * extended to every supported platform:
 *   - Linux / Android: dlopen / dlsym / dlclose (<dlfcn.h>)
 *   - Windows:         LoadLibraryA / GetProcAddress / FreeLibrary
 *
 * A mod library may export (extern "C"):
 *   int         rg_mod_init();      optional; non-zero return aborts load
 *   const char* rg_mod_name();      optional display name
 *   void        rg_mod_shutdown();  optional, called on unload
 *
 * Config schema (parsed by Meta::Meta_Parser), one section per mod:
 *   [mod.hello]
 *   path = mods/libhello.so   # .so on Linux/Android, .dll on Windows
 *   enabled = true            # optional, default true
 *
 * Logging goes through LogPost (RG_HIDDEN_LOGPOST).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#include "meta/set.hpp"

#if defined(_WIN32)
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#elif defined(__linux__) || defined(__ANDROID__)
  #include <dlfcn.h>
#endif

namespace Rinegine::Kernel {

  inline LogPost RG_HIDDEN_LOGPOST;

  /**
   * @brief One dynamically loaded mod library.
   *
   * Non-copyable; movable handles are not offered — the ModManager owns
   * the mods for their whole lifetime.
   */
  class Mod {
  public:
    using InitFn = int (*)();
    using NameFn = const char* (*)();
    using ShutdownFn = void (*)();

    Mod() = default;
    Mod(const Mod&) = delete;
    Mod& operator=(const Mod&) = delete;
    ~Mod() { unload(); }

    /**
     * @brief Opens the library and calls rg_mod_init when present.
     * @return true on success; on failure the handle is closed again.
     */
    bool load(const String& path) {
      unload();
      m_path = path;
#if defined(_WIN32)
      m_handle = reinterpret_cast<void*>(LoadLibraryA(path.c_str()));
#elif defined(__linux__) || defined(__ANDROID__)
      m_handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#else
      m_handle = nullptr;
#endif
      if (m_handle == nullptr) {
        RG_LOGPOST_WARN_SILENT((String("mod load failed: ") + path).c_str());
        return false;
      }
      InitFn init = reinterpret_cast<InitFn>(symbol("rg_mod_init"));
      if (init != nullptr && init() != 0) {
        RG_LOGPOST_WARN_SILENT((String("rg_mod_init failed: ") + path).c_str());
        close_handle();
        return false;
      }
      NameFn name_fn = reinterpret_cast<NameFn>(symbol("rg_mod_name"));
      m_name = name_fn != nullptr ? String(name_fn()) : path;
      m_shutdown = reinterpret_cast<ShutdownFn>(symbol("rg_mod_shutdown"));
      RG_LOGPOST_INFO_SILENT((String("mod loaded: ") + m_name).c_str());
      return true;
    }

    /// Calls rg_mod_shutdown (when present) and closes the library.
    void unload() {
      if (m_handle == nullptr)
        return;
      if (m_shutdown != nullptr)
        m_shutdown();
      close_handle();
      m_name = "";
      m_path = "";
      m_shutdown = nullptr;
    }

    /// Resolves an exported symbol, or null.
    void* symbol(const String& name) {
      if (m_handle == nullptr)
        return nullptr;
#if defined(_WIN32)
      return reinterpret_cast<void*>(
        GetProcAddress(reinterpret_cast<HMODULE>(m_handle), name.c_str()));
#elif defined(__linux__) || defined(__ANDROID__)
      return dlsym(m_handle, name.c_str());
#else
      return nullptr;
#endif
    }

    bool loaded() const { return m_handle != nullptr; }
    const String& path() const { return m_path; }
    const String& name() const { return m_name; }

  private:
    void* m_handle = nullptr;
    String m_path;
    String m_name;
    ShutdownFn m_shutdown = nullptr;

    void close_handle() {
      if (m_handle == nullptr)
        return;
#if defined(_WIN32)
      FreeLibrary(reinterpret_cast<HMODULE>(m_handle));
#elif defined(__linux__) || defined(__ANDROID__)
      dlclose(m_handle);
#endif
      m_handle = nullptr;
    }
  };

  /**
   * @brief Loads and owns the mods listed in a Meta config.
   *
   * Every `[mod.<id>]` section with enabled != false is loaded in file
   * order; failures are logged and skipped.
   */
  class ModManager {
  public:
    ModManager() = default;
    ModManager(const ModManager&) = delete;
    ModManager& operator=(const ModManager&) = delete;
    ~ModManager() { unload_all(); }

    /**
     * @brief Parses the config and loads every enabled mod.
     * @return number of mods successfully loaded (0 on parse error).
     */
    size_t load_config(const String& config_path) {
      Meta::Meta_Parser parser;
      if (!parser.parse_file(config_path)) {
        RG_LOGPOST_WARN_SILENT((String("mod config error: ") + parser.error()).c_str());
        return 0;
      }
      const Meta::Config& cfg = parser.config();
      size_t loaded = 0;
      for (size_t i = 0; i < cfg.sections.size(); ++i) {
        const Meta::Section& s = cfg.sections[i];
        if (!s.name.starts_with("mod."))
          continue;
        if (!cfg.get_bool(s.name, "enabled", true))
          continue;
        String path = cfg.get_string(s.name, "path");
        if (path.empty()) {
          RG_LOGPOST_WARN_SILENT((String("mod section without path: ") + s.name).c_str());
          continue;
        }
        Mod* mod = new Mod();
        if (mod->load(path)) {
          m_mods.push_back(mod);
          ++loaded;
        }
        else {
          delete mod;
        }
      }
      return loaded;
    }

    /// Loads a single library directly (no config).
    bool load(const String& path) {
      Mod* mod = new Mod();
      if (!mod->load(path)) {
        delete mod;
        return false;
      }
      m_mods.push_back(mod);
      return true;
    }

    /// Unloads every mod (shutdown hooks run in reverse load order).
    void unload_all() {
      for (size_t i = m_mods.size(); i > 0; --i) {
        m_mods[i - 1]->unload();
        delete m_mods[i - 1];
      }
      m_mods.resize(0);
    }

    size_t count() const { return m_mods.size(); }
    Mod& at(size_t index) { return *m_mods[index]; }
    const Mod& at(size_t index) const { return *m_mods[index]; }

  private:
    Array<Mod*> m_mods;
  };

} // namespace Rinegine::Kernel