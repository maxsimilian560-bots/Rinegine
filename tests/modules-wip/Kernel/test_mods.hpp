#pragma once
/**
 * @file
 * @brief Tests for the mod system (include/mod.hpp): dynamic library
 * loading directly and through a Meta config.
 *
 * Requires the example mod built by build.sh:
 *   tests/modules-wip/Kernel/build/libhello_mod.so
 * Run from the framework root (paths in the configs are relative to it).
 */

namespace Rinegine::Kernel::Tests {

  inline const char* HelloModPath() {
    return "tests/modules-wip/Kernel/build/libhello_mod.so";
  }

  RGT_CASE(mods, load_direct) {
    Mod mod;
    RGT_REQUIRE(mod.load(String(HelloModPath())));
    RGT_CHECK(mod.loaded());
    RGT_CHECK(mod.name() == "hello_mod");
    RGT_CHECK(mod.path() == HelloModPath());

    using AddFn = int (*)(int, int);
    AddFn add = reinterpret_cast<AddFn>(mod.symbol("rg_mod_add"));
    RGT_REQUIRE(add != nullptr);
    RGT_CHECK(add(2, 3) == 5);
    RGT_CHECK(mod.symbol("rg_no_such_symbol") == nullptr);

    using CountFn = int (*)();
    CountFn inits = reinterpret_cast<CountFn>(mod.symbol("rg_mod_init_calls"));
    RGT_REQUIRE(inits != nullptr);
    RGT_CHECK(inits() == 1);

    mod.unload();
    RGT_CHECK(!mod.loaded());
    RGT_CHECK(mod.symbol("rg_mod_add") == nullptr);
    mod.unload(); // double unload is safe
  }

  RGT_CASE(mods, shutdown_hook) {
    // A second handle keeps the library mapped across mod.unload(), so
    // the shutdown counter stays observable (dlclose would otherwise
    // unmap the library and reset its static state).
    Mod keep;
    RGT_REQUIRE(keep.load(String(HelloModPath())));
    Mod mod;
    RGT_REQUIRE(mod.load(String(HelloModPath())));
    using CountFn = int (*)();
    CountFn shutdowns = reinterpret_cast<CountFn>(keep.symbol("rg_mod_shutdown_calls"));
    RGT_REQUIRE(shutdowns != nullptr);
    int before = shutdowns();
    mod.unload();
    RGT_CHECK(shutdowns() == before + 1);
    keep.unload();
  }

  RGT_CASE(mods, missing_library) {
    Mod mod;
    RGT_CHECK(!mod.load(String("tests/modules-wip/Kernel/build/no_such_mod.so")));
    RGT_CHECK(!mod.loaded());
  }

  RGT_CASE(mods, config_load) {
    String cfg_path(".rgk_tmp/mods_cfg.ini");
    String content = String(
      "# mod config\n"
      "[mod.hello]\n"
      "path = ") + HelloModPath() + "\n"
      "enabled = true\n"
      "[mod.disabled]\n"
      "path = " + HelloModPath() + "\n"
      "enabled = false\n"
      "[mod.broken]\n"
      "path = tests/modules-wip/Kernel/build/no_such_mod.so\n";
    WriteTextFile(cfg_path, content);

    ModManager mgr;
    RGT_CHECK(mgr.load_config(cfg_path) == 1);
    RGT_CHECK(mgr.count() == 1);
    RGT_CHECK(mgr.at(0).name() == "hello_mod");
    mgr.unload_all();
    RGT_CHECK(mgr.count() == 0);
  }

  RGT_CASE(mods, config_default_enabled) {
    String cfg_path(".rgk_tmp/mods_default.ini");
    WriteTextFile(cfg_path, String("[mod.hello]\npath = ") + HelloModPath() + "\n");
    ModManager mgr;
    RGT_CHECK(mgr.load_config(cfg_path) == 1); // enabled defaults to true
    RGT_CHECK(mgr.load(String(HelloModPath()))); // direct load alongside
    RGT_CHECK(mgr.count() == 2);
  }

  RGT_CASE(mods, config_errors) {
    ModManager mgr;
    RGT_CHECK(mgr.load_config(String(".rgk_tmp/no_such_mods.ini")) == 0);
    String bad_path(".rgk_tmp/mods_bad.ini");
    WriteTextFile(bad_path, String("[mod.x]\npath =\n"));
    RGT_CHECK(mgr.load_config(bad_path) == 0);
    String nopath_path(".rgk_tmp/mods_nopath.ini");
    WriteTextFile(nopath_path, String("[mod.x]\nenabled = true\n"));
    RGT_CHECK(mgr.load_config(nopath_path) == 0);
    RGT_CHECK(mgr.count() == 0);
  }

} // namespace Rinegine::Kernel::Tests