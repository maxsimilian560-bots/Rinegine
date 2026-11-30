#pragma once
/**
 * @file
 * @brief Tests for the Meta config subsystem: lexer + Meta_Parser
 * (include/meta/). Suites: meta_lexer, meta_parser.
 */

namespace Rinegine::Kernel::Tests {

  inline void WriteTextFile(const String& path, const String& content) {
    CreateFolder(String(".rgk_tmp"));
    Stream w = File::open(path.c_str(),
      File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
    w.write(content.c_str(), content.size());
    w.close_stream();
  }

  // ---- meta_lexer ------------------------------------------------------

  RGT_CASE(meta_lexer, punctuation_and_newlines) {
    Meta::Lexer lex(String("[s]\nk = v\n"));
    Meta::Token t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::LBracket);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Identifier && t.text == "s");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::RBracket);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Newline);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Identifier && t.text == "k");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Equal);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Identifier && t.text == "v");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Newline);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::End);
  }

  RGT_CASE(meta_lexer, strings_and_escapes) {
    Meta::Lexer lex(String("\"hello \\\"world\\\"\\n\\t\\\\\""));
    Meta::Token t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::String);
    RGT_CHECK(t.text == "hello \"world\"\n\t\\");
    RGT_CHECK(lex.next().type == Meta::TokenType::End);
  }

  RGT_CASE(meta_lexer, numbers_and_paths) {
    Meta::Lexer lex(String("42 -3.5 +2e-3 mods/libhello.so C:\\mods\\a.dll"));
    Meta::Token t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Number && t.text == "42");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Number && t.text == "-3.5");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Number && t.text == "+2e-3");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Identifier && t.text == "mods/libhello.so");
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Identifier && t.text == "C:\\mods\\a.dll");
  }

  RGT_CASE(meta_lexer, comments_and_positions) {
    Meta::Lexer lex(String("# comment\n; another\nkey = 1"));
    Meta::Token t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Newline && t.line == 1);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Newline && t.line == 2);
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Identifier && t.line == 3 && t.column == 1);
    t = lex.next(); // '='
    t = lex.next();
    RGT_CHECK(t.type == Meta::TokenType::Number && t.column == 7);
  }

  RGT_CASE(meta_lexer, errors) {
    Meta::Lexer lex1(String("\"unterminated"));
    RGT_CHECK(lex1.next().type == Meta::TokenType::Invalid);
    Meta::Lexer lex2(String("\"bad\\q\""));
    RGT_CHECK(lex2.next().type == Meta::TokenType::Invalid);
    Meta::Lexer lex3(String("`"));
    Meta::Token t = lex3.next();
    RGT_CHECK(t.type == Meta::TokenType::Invalid);
    Meta::Lexer lex4(String("\"line\nbreak\""));
    RGT_CHECK(lex4.next().type == Meta::TokenType::Invalid);
  }

  // ---- meta_parser -----------------------------------------------------

  RGT_CASE(meta_parser, root_and_sections) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "title = demo\n"
      "[mods]\n"
      "path = lib/a.so\n"
      "[other]\n"
      "x = 1\n")));
    const Meta::Config& c = p.config();
    RGT_CHECK(c.sections.size() == 3);
    RGT_CHECK(c.get_string("", "title") == "demo");
    RGT_CHECK(c.get_string("mods", "path") == "lib/a.so");
    RGT_CHECK(c.get_number("other", "x") == 1);
    RGT_CHECK(c.section("missing") == nullptr);
  }

  RGT_CASE(meta_parser, value_kinds) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "s = \"quoted text\"\n"
      "bare = hello\n"
      "n = 42\n"
      "b = true\n"
      "list = [a, \"b c\", 3]\n"
      "empty = []\n")));
    const Meta::Config& c = p.config();
    RGT_CHECK(c.find("", "s")->kind == Meta::Value::Kind::String);
    RGT_CHECK(c.get_string("", "s") == "quoted text");
    RGT_CHECK(c.get_string("", "bare") == "hello");
    RGT_CHECK(c.find("", "n")->kind == Meta::Value::Kind::Number);
    RGT_CHECK(c.find("", "b")->kind == Meta::Value::Kind::Bool);
    const Meta::Value* list = c.find("", "list");
    RGT_CHECK(list->kind == Meta::Value::Kind::List);
    RGT_CHECK(list->items.size() == 3);
    RGT_CHECK(list->items[1] == "b c" && list->items[2] == "3");
    RGT_CHECK(c.find("", "empty")->items.size() == 0);
  }

  RGT_CASE(meta_parser, bool_words) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "a = TRUE\nb = False\nc = yes\nd = NO\ne = on\nf = off\n")));
    const Meta::Config& c = p.config();
    RGT_CHECK(c.get_bool("", "a") == true);
    RGT_CHECK(c.get_bool("", "b") == false);
    RGT_CHECK(c.get_bool("", "c") == true);
    RGT_CHECK(c.get_bool("", "d") == false);
    RGT_CHECK(c.get_bool("", "e") == true);
    RGT_CHECK(c.get_bool("", "f") == false);
    RGT_CHECK(c.get_bool("", "missing", true) == true);
  }

  RGT_CASE(meta_parser, number_forms) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "i = -7\nd = 3.25\ne = 2e3\nf = 1.5e-2\nneg = -0.5\n")));
    const Meta::Config& c = p.config();
    RGT_CHECK(c.get_number("", "i") == -7);
    RGT_CHECK(c.get_number("", "d") == 3.25);
    RGT_CHECK(c.get_number("", "e") == 2000);
    RGT_CHECK(c.get_number("", "f") == 0.015);
    RGT_CHECK(c.get_number("", "neg") == -0.5);
    RGT_CHECK(c.get_number("", "missing", 9) == 9);
  }

  RGT_CASE(meta_parser, comments_and_blank_lines) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "# header comment\n\n"
      "[s] ; trailing comment\n"
      "k = v # inline comment\n\n"
      "; full line\n")));
    RGT_CHECK(p.config().get_string("s", "k") == "v");
  }

  RGT_CASE(meta_parser, errors) {
    Meta::Meta_Parser p;
    RGT_CHECK(!p.parse(String("[s]\n[s]\nk = 1\n")));
    RGT_CHECK(p.error().contains("duplicate section"));
    RGT_CHECK(!p.parse(String("k = 1\nk = 2\n")));
    RGT_CHECK(p.error().contains("duplicate key"));
    RGT_CHECK(!p.parse(String("k 1\n")));
    RGT_CHECK(p.error().contains("'='"));
    RGT_CHECK(!p.parse(String("[s\n")));
    RGT_CHECK(!p.parse(String("k =\n")));
    RGT_CHECK(!p.parse(String("k = [a\nb]\n")));
    RGT_CHECK(!p.parse(String("k = \"unterminated\n")));
    RGT_CHECK(p.error().starts_with("line "));
  }

  RGT_CASE(meta_parser, file_roundtrip) {
    String path(".rgk_tmp/meta_cfg.ini");
    WriteTextFile(path, String("[mod.hello]\npath = lib/hello.so\nenabled = true\n"));
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse_file(path));
    RGT_CHECK(p.config().get_string("mod.hello", "path") == "lib/hello.so");
    RGT_CHECK(p.config().get_bool("mod.hello", "enabled"));
    Meta::Meta_Parser missing;
    RGT_CHECK(!missing.parse_file(String(".rgk_tmp/no_such_file.ini")));
    RGT_CHECK(missing.error().contains("file not found"));
  }

} // namespace Rinegine::Kernel::Tests