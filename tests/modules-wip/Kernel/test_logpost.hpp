#pragma once
/**
 * @file
 * @brief Tests for the LogPost system (include/logpost.hpp): raw buffer
 * lifecycle, formatting, labels, level filtering, macros, static posts.
 */

using Rinegine::Kernel::LogPost;

static_assert(!Util::is_copy_constructible_v<LogPost>);
static_assert(!Util::is_copy_assignable_v<LogPost>);

RGT_CASE(logpost, default_empty) {
  LogPost lp;
  RGT_CHECK(lp.empty());
  RGT_CHECK(lp.size() == 0);
  RGT_CHECK(lp.capacity() == 0);
  RGT_CHECK(lp.data() == nullptr);
  RGT_CHECK(strcmp(lp.c_str(), "") == 0);
}

RGT_CASE(logpost, silent_buffer) {
  LogPost lp;
  lp.log(Rinegine::Log::INFO, "hello-post", false, "lbl");
  RGT_CHECK(!lp.empty());
  RGT_CHECK(lp.size() == strlen(lp.c_str()));
  RGT_CHECK(strncmp(lp.c_str(), "[INFO / lbl] hello-post\n", 24) == 0);
  RGT_CHECK(lp.c_str()[lp.size()] == '\0');
}

RGT_CASE(logpost, print_capture) {
  LogPost lp;
  Tests::StdoutCapture cap(String(".rgk_tmp/logpost_print.txt"));
  lp.log(Rinegine::Log::INFO, "printed-msg", true, "lbl");
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("[INFO / lbl] printed-msg")));
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("printed-msg")));
}

RGT_CASE(logpost, explicit_label) {
  LogPost lp;
  lp.log(Rinegine::Log::ERR, "x", false, "my-label");
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("my-label")));
  RGT_CHECK(!Tests::Contains(String(lp.c_str()), String("test_logpost.hpp")));
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("[ERROR /")));
}

RGT_CASE(logpost, auto_label) {
  LogPost lp;
  lp.log(Rinegine::Log::INFO, "x", false);
  String msg(lp.c_str());
  RGT_CHECK(Tests::Contains(msg, String("test_logpost.hpp:")));
  RGT_CHECK(Tests::Contains(msg, String("[")));
  RGT_CHECK(Tests::Contains(msg, String("logpost_auto_label")));
}

RGT_CASE(logpost, growth) {
  LogPost lp;
  lp.log(Rinegine::Log::INFO, "small", false, "l");
  size_t first_cap = lp.capacity();
  RGT_CHECK(first_cap > 0);

  String big(10000, 'x');
  lp.log(Rinegine::Log::INFO, big.c_str(), false, "l");
  RGT_CHECK(lp.capacity() > first_cap);
  RGT_CHECK(lp.size() > 10000);
  RGT_CHECK(lp.c_str()[lp.size() - 1] == '\n');
  RGT_CHECK(lp.c_str()[lp.size() - 2] == 'x');
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("[INFO / l] xxxxx")));

  lp.log(Rinegine::Log::INFO, "tiny", false, "l");
  RGT_CHECK(lp.size() < 100); // buffer reused, message replaced
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("tiny")));
}

RGT_CASE(logpost, clear_frees) {
  LogPost lp;
  lp.log(Rinegine::Log::INFO, "to-be-cleared", false, "l");
  RGT_CHECK(!lp.empty());
  lp.clear();
  RGT_CHECK(lp.empty());
  RGT_CHECK(lp.size() == 0);
  RGT_CHECK(lp.capacity() == 0);
  RGT_CHECK(lp.data() == nullptr);
  RGT_CHECK(strcmp(lp.c_str(), "") == 0);
  lp.log(Rinegine::Log::INFO, "reborn", false, "l"); // usable after clear
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("reborn")));
}

RGT_CASE(logpost, level_filter) {
  LogPost lp;
  uint8_t saved = Debug::Log_Level;
  Debug::Log_Level = Rinegine::Log::ERR;
  lp.log(Rinegine::Log::DEBUG, "filtered-out", false, "l");
  RGT_CHECK(lp.empty());
  lp.log(Rinegine::Log::ERR, "passes", false, "l");
  RGT_CHECK(!lp.empty());
  Debug::Log_Level = saved;
}

RGT_CASE(logpost, level_tags) {
  LogPost lp;
  uint8_t saved = Debug::Log_Level;
  Debug::Log_Level = 5; // MEM (5) is above the default level (4)
  lp.log(Rinegine::Log::CRITICAL, "m", false, "l");
  RGT_CHECK(strncmp(lp.c_str(), "[FATAL /", 8) == 0);
  lp.log(Rinegine::Log::ERR, "m", false, "l");
  RGT_CHECK(strncmp(lp.c_str(), "[ERROR /", 8) == 0);
  lp.log(Rinegine::Log::WARNING, "m", false, "l");
  RGT_CHECK(strncmp(lp.c_str(), "[WARN /", 7) == 0);
  lp.log(Rinegine::Log::INFO, "m", false, "l");
  RGT_CHECK(strncmp(lp.c_str(), "[INFO /", 7) == 0);
  lp.log(Rinegine::Log::DEBUG, "m", false, "l");
  RGT_CHECK(strncmp(lp.c_str(), "[DEBUG /", 8) == 0);
  lp.log(Rinegine::Log::MEM, "m", false, "l");
  RGT_CHECK(strncmp(lp.c_str(), "[MEM /", 6) == 0);
  Debug::Log_Level = saved;
}

namespace RGT_LogPost {
  struct Holder {
    RG_LOGPOST_CREATE_STATIC();
    static void run() {
      RG_LOGPOST_INFO_SILENT("static-ok");
    }
  };
}

RGT_CASE(logpost, static_in_class) {
  RGT_LogPost::Holder::run();
  RGT_CHECK(Tests::Contains(String(RGT_LogPost::Holder::RG_HIDDEN_LOGPOST.c_str()),
    String("static-ok")));
  RGT_CHECK(Tests::Contains(String(RGT_LogPost::Holder::RG_HIDDEN_LOGPOST.c_str()),
    String("[INFO /")));
}

RGT_CASE(logpost, local_macros) {
  uint8_t saved = Debug::Log_Level;
  Debug::Log_Level = 5; // allow MEM records
  Tests::StdoutCapture cap(String(".rgk_tmp/logpost_macros.txt"));
  RG_LOGPOST_CREATE();
  RG_LOGPOST_ERROR2("err-msg", "lbl");
  RGT_CHECK(Tests::Contains(String(RG_HIDDEN_LOGPOST.c_str()), String("[ERROR / lbl] err-msg")));
  RG_LOGPOST_WARN_SILENT2("warn-msg", "lbl2");
  RGT_CHECK(Tests::Contains(String(RG_HIDDEN_LOGPOST.c_str()), String("[WARN / lbl2] warn-msg")));
  RG_LOGPOST_CRITIACL_SILENT("crit"); // reference spelling kept as alias
  RGT_CHECK(Tests::Contains(String(RG_HIDDEN_LOGPOST.c_str()), String("[FATAL /")));
  RG_LOGPOST_MEM_SILENT("mem");
  RGT_CHECK(Tests::Contains(String(RG_HIDDEN_LOGPOST.c_str()), String("[MEM /")));
  RG_LOGPOST_DEBUG_SILENT("dbg");
  RGT_CHECK(Tests::Contains(String(RG_HIDDEN_LOGPOST.c_str()), String("[DEBUG /")));
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("[ERROR / lbl] err-msg"))); // print=true path
  Debug::Log_Level = saved;
}

RGT_CASE(logpost, null_text) {
  LogPost lp;
  lp.log(Rinegine::Log::INFO, nullptr, false, "l");
  RGT_CHECK(Tests::Contains(String(lp.c_str()), String("[INFO / l]")));
}

RGT_CASE(logpost, destructor_scope) {
  {
    LogPost lp;
    lp.log(Rinegine::Log::INFO, "scoped", false, "l");
    RGT_CHECK(!lp.empty());
  } // destructor frees the pages; must not crash
  // allocator/pages still healthy: a fresh LogPost works after the scope
  LogPost lp2;
  lp2.log(Rinegine::Log::INFO, "after-scope", false, "l");
  RGT_CHECK(Tests::Contains(String(lp2.c_str()), String("after-scope")));
}
