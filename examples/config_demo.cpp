/**
 * @file
 * @brief Системный пример: Meta-конфиги (Lexer/Meta_Parser/write_config)
 * и утилиты String (split/trim/replace/to_lower). Разбирает встроенный
 * конфиг (или файл из аргумента), печатает типизированные значения,
 * сериализует обратно и проверяет round-trip.
 *
 * Сборка (из корня фреймворка):
 *   echo /abs/linux-wkernel.rgset | ./bin/rgcmd
 *   echo /abs/config_demo.rgset | ./bin/rgcmd
 * Запуск: ./config_demo [path/to/config.ini]
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>

namespace K = Rinegine::Kernel;

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;

  const char* embedded =
    "# Rinegine demo config\n"
    "title = \"Rinegine config demo\"\n"
    "[video]\n"
    "width = 1280\n"
    "height = 720\n"
    "fullscreen = false\n"
    "gamma = 2.2\n"
    "[audio]\n"
    "volume = 0.8\n"
    "device = default\n"
    "tags = [music, \"sound fx\", 42]\n";

  Meta::Meta_Parser parser;
  bool ok;
  if (Main::Arguments.size() > 1) {
    String path = Main::Arguments[1];
    ok = parser.parse_file(path);
    rg_cout << "config_demo: parsing file " << path.c_str() << "\n";
  }
  else {
    ok = parser.parse(String(embedded));
    rg_cout << "config_demo: parsing embedded config\n";
  }
  if (!ok) {
    rg_cout << "config_demo: parse error: " << parser.error().c_str() << "\n";
    return 1;
  }

  const Meta::Config& cfg = parser.config();
  rg_cout << "  title      = " << cfg.get_string("", "title").c_str() << "\n";
  rg_cout << "  width      = " << to_string(static_cast<long long>(cfg.get_number("video", "width"))).c_str() << "\n";
  rg_cout << "  height     = " << to_string(static_cast<long long>(cfg.get_number("video", "height"))).c_str() << "\n";
  rg_cout << "  fullscreen = " << (cfg.get_bool("video", "fullscreen") ? "true" : "false") << "\n";
  rg_cout << "  gamma      = " << to_string(cfg.get_number("video", "gamma")).c_str() << "\n";
  rg_cout << "  volume     = " << to_string(cfg.get_number("audio", "volume")).c_str() << "\n";
  const Meta::Value* tags = cfg.find("audio", "tags");
  if (tags && tags->kind == Meta::Value::Kind::List) {
    rg_cout << "  tags       = [";
    for (size_t i = 0; i < tags->items.size(); ++i) {
      if (i) rg_cout << ", ";
      rg_cout << tags->items[i].c_str();
    }
    rg_cout << "]\n";
  }

  // Round-trip: serialize and parse back, compare a few values.
  String text = Meta::write_config(cfg);
  Meta::Meta_Parser again;
  if (!again.parse(text)) {
    rg_cout << "config_demo: round-trip FAILED: " << again.error().c_str() << "\n";
    return 1;
  }
  bool same = again.config().get_string("", "title") == cfg.get_string("", "title")
           && again.config().get_number("video", "width") == cfg.get_number("video", "width")
           && again.config().get_bool("video", "fullscreen") == cfg.get_bool("video", "fullscreen");
  rg_cout << "config_demo: write_config round-trip " << (same ? "OK" : "MISMATCH") << "\n";
  if (!same) return 1;

  // String utilities on a CSV line.
  String csv = "  Apple , Banana , Cherry  ";
  Array<String> parts = csv.trim().split(",");
  rg_cout << "config_demo: split/trim/replace:\n";
  for (size_t i = 0; i < parts.size(); ++i)
    rg_cout << "  [" << to_string(i).c_str() << "] " << parts[i].trim().to_lower().c_str() << "\n";
  String joined = parts[0].trim() + " | " + parts[1].trim();
  rg_cout << "  joined: " << joined.replace(" | ", " -> ").c_str() << "\n";

  rg_cout << "config_demo: done\n";
  return 0;
}