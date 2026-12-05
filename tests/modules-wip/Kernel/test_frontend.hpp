#pragma once
/**
 * @file
 * @brief Tests for the frontend improvements: .hpp entry aliases,
 * namespace aliases from Shorts, and the RG_MAIN() spelling.
 */

// IDE-friendly .hpp aliases must compile and be idempotent with the
// extensionless entries already included by main.cpp.
#include <Rinegine/WIP/Kernel.hpp>
#include <Rinegine/WIP/Shorts.hpp>

// RG_MAIN() expands to a declaration of rg_main; this compile-time check
// proves the macro spelling is valid (the definition lives in main.cpp).
RG_MAIN();

RGT_CASE(frontend, namespace_aliases) {
  rg::Kernel::String lower("ok"); // lowercase alias from Shorts
  RG::Kernel::String upper("ok"); // uppercase alias from Shorts
  rg::K::String via_k("ok");      // module alias from Shorts (inside Rinegine)
  RGT_CHECK(lower == "ok");
  RGT_CHECK(upper == lower);
  RGT_CHECK(via_k == lower);
}

RGT_CASE(frontend, hpp_entry_aliases) {
  // The .hpp includes above already proved compilation; verify the types
  // they expose are the very same kernel types.
  rg::Kernel::Array<int> a{ 1, 2, 3 };
  RGT_CHECK(a.size() == 3);
  RGT_CHECK(a.back() == 3);
}

RGT_CASE(frontend, canonical_aliases) {
  // snake_case-алиасы (include/kernel.hpp) форвардят в legacy-функции:
  // результаты обязаны совпадать, старые имена продолжают работать.
  String s("Hello World");
  RGT_CHECK(is_substring_at('H', s) == isSubstringAt('H', s));
  RGT_CHECK(is_substring_at(String("Hello"), s) == isSubstringAt(String("Hello"), s));
  RGT_CHECK(is_substring_at(s, String("Hello World")) == isSubstringAt(s, String("Hello World")));
  WString w(L"Hello");
  RGT_CHECK(is_substring_at(L'H', w) == isSubstringAt(L'H', w));
  RGT_CHECK(is_substring_at(s, w) == isSubstringAt(s, w));
  RGT_CHECK(to_lower_str(String("HeLLo")) == "hello");
  RGT_CHECK(to_lower_str(String("HeLLo")) == tolowstr(String("HeLLo")));

  RGT_CHECK(create_folder(String(".rgk_tmp_alias")));
  RGT_CHECK(is_directory(String(".rgk_tmp_alias")));
  RGT_CHECK(is_directory(String(".rgk_tmp_alias")) == isDirectory(String(".rgk_tmp_alias")));
  String path(".rgk_tmp_alias/note.txt");
  Stream ws = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  RGT_REQUIRE(!Flags::has(ws.flags, STREAM_ERROR));
  ws.write("alias", 5);
  ws.close_stream();
  RGT_CHECK(is_file(path));
  RGT_CHECK(is_file(path) == RG_IsFile(path));
  RGT_CHECK(file_load(path) == "alias");
  RGT_CHECK(file_load(path) == FileLoad(path));
  RGT_CHECK(get_type_path(path) == "txt");
  RGT_CHECK(get_type_path(path) == GetTypePath(path));
  RGT_CHECK(remove_folder(String(".rgk_tmp_alias")));
  RGT_CHECK(!is_directory(String(".rgk_tmp_alias")));
  RGT_CHECK(get_last_error_string(0) == GetLastErrorString(0));

  // WString-перегрузки папок: компиляционная проверка адресом
  // (runtime WString-операции папок покрыты не во всех средах).
  auto* cd_w = static_cast<bool(*)(WString)>(&create_folder);
  auto* rd_w = static_cast<bool(*)(WString)>(&remove_folder);
  auto* id_w = static_cast<bool(*)(WString)>(&is_directory);
  RGT_CHECK(cd_w != nullptr && rd_w != nullptr && id_w != nullptr);
}

RGT_CASE(frontend, canonical_aliases_system) {
  // Состояние клавиш и цвет консоли: алиасы дают те же ответы.
  RGT_CHECK(key_is(0, false) == KeyIs(0, false));
  RGT_CHECK(key_is_press(0, false) == KeyIsPress(0, false));
  RGT_CHECK(test_key_is(0, false) == TestKeyIs(0, false));
  set_color_console(7); // форвард в SetColorConsole, без побочных эффектов

  // open/run_program запускают внешние процессы — намеренно НЕ вызываются
  // (см. README сюиты); проверяется существование и сигнатура алиасов.
  auto* open_fn = static_cast<void(*)(String)>(&open);
  auto* run_fn = &run_program;
  RGT_CHECK(open_fn != nullptr);
  RGT_CHECK(run_fn != nullptr);
}

RGT_CASE(frontend, new_api_smoke) {
  // One pass over the headline additions, using only frontend spellings.
  rg::Kernel::String s("Hello, World");
  RGT_CHECK(s.starts_with("Hello"));
  RGT_CHECK(s.find("World") == 7);
  RGT_CHECK(s.substr(7) == "World");
  RGT_CHECK("Hello, World" == s);
  RGT_CHECK(rg::Kernel::to_string(1.5) == "1.5");

  rg::Kernel::Array<int> a(rg::Kernel::array_reserve, 8);
  RGT_CHECK(a.empty());
  a.push_back(4);
  a.insert(0, 3);
  RGT_CHECK((a == rg::Kernel::Array<int>{ 3, 4 }));

  rg::Kernel::List<int> list;
  list.push(1);
  RGT_CHECK(*list.front() == 1);
}
