#pragma once
/**
 * @file
 * @brief Tests for the overnight framework improvements: String
 * utilities (string_utils), Array::sort (array_sort), Meta config
 * serializer (meta_writer).
 */

namespace Rinegine::Kernel::Tests {

  // ---- string_utils ----------------------------------------------------

  RGT_CASE(string_utils, from_char) {
    RGT_CHECK(String::from_char('x') == "x");
    RGT_CHECK(String::from_char('x').size() == 1);
    RGT_CHECK(String::from_char('\0').size() == 1);
    RGT_CHECK(String::from_char('a') + String::from_char('b') == "ab");
  }

  RGT_CASE(string_utils, trim_family) {
    String s = " \t hello \n ";
    RGT_CHECK(s.trim_left() == "hello \n ");
    RGT_CHECK(s.trim_right() == " \t hello");
    RGT_CHECK(s.trim() == "hello");
    RGT_CHECK(String("   ").trim().empty());
    RGT_CHECK(String("").trim().empty());
    RGT_CHECK(String("abc").trim() == "abc");
    RGT_CHECK(String("\v\f\r\n").trim().empty());
  }

  RGT_CASE(string_utils, split_basic) {
    Array<String> parts = String("a,b,c").split(",");
    RGT_CHECK(parts.size() == 3);
    RGT_CHECK(parts[0] == "a" && parts[1] == "b" && parts[2] == "c");
    Array<String> words = String("one  two").split(" ");
    RGT_CHECK(words.size() == 3); // empty middle part kept
    RGT_CHECK(words[1].empty());
    Array<String> trail = String("a,").split(",");
    RGT_CHECK(trail.size() == 2 && trail[1].empty());
    Array<String> whole = String("abc").split(",");
    RGT_CHECK(whole.size() == 1 && whole[0] == "abc");
  }

  RGT_CASE(string_utils, split_edges) {
    Array<String> chars = String("abc").split("");
    RGT_CHECK(chars.size() == 3);
    RGT_CHECK(chars[0] == "a" && chars[2] == "c");
    Array<String> empty = String("").split(",");
    RGT_CHECK(empty.size() == 1 && empty[0].empty());
    Array<String> multi = String("a::b::").split("::");
    RGT_CHECK(multi.size() == 3);
    RGT_CHECK(multi[0] == "a" && multi[1] == "b" && multi[2].empty());
    Array<String> by_str = String("x-y").split(String("-"));
    RGT_CHECK(by_str.size() == 2 && by_str[1] == "y");
  }

  RGT_CASE(string_utils, replace_all) {
    RGT_CHECK(String("aaa").replace("a", "bb") == "bbbbbb");
    RGT_CHECK(String("hello world").replace("o", "0") == "hell0 w0rld");
    RGT_CHECK(String("abc").replace("x", "y") == "abc");
    RGT_CHECK(String("abc").replace("", "y") == "abc"); // empty from: copy
    RGT_CHECK(String("aaa").replace("a", "") == "");
    RGT_CHECK(String("abab").replace("ab", "c") == "cc");
    RGT_CHECK(String("foo").replace(String("o"), String("0")) == "f00");
  }

  RGT_CASE(string_utils, case_ascii) {
    RGT_CHECK(String("Hello, World!").to_lower() == "hello, world!");
    RGT_CHECK(String("Hello, World!").to_upper() == "HELLO, WORLD!");
    RGT_CHECK(String("").to_lower().empty());
    // UTF-8 bytes untouched (ASCII-only case mapping)
    String ru = "Привет ABC";
    RGT_CHECK(ru.to_lower() == "Привет abc");
    RGT_CHECK(ru.to_upper() == "Привет ABC");
    RGT_CHECK(String("abc").to_lower().c_str() != nullptr);
  }

  RGT_CASE(string_utils, chained) {
    String csv = "  Apple , Banana , Cherry  ";
    Array<String> parts = csv.trim().split(",");
    RGT_CHECK(parts.size() == 3);
    RGT_CHECK(parts[0].trim().to_lower() == "apple");
    RGT_CHECK(parts[2].trim().to_upper() == "CHERRY");
    String joined = parts[0].trim() + "/" + parts[1].trim();
    RGT_CHECK(joined.replace("/", ", ") == "Apple, Banana");
  }

  // ---- array_sort ------------------------------------------------------

  RGT_CASE(array_sort, ints_default) {
    Array<int> a;
    a.push_back(5); a.push_back(1); a.push_back(4); a.push_back(2); a.push_back(3);
    a.sort();
    RGT_CHECK(a[0] == 1 && a[4] == 5);
    RGT_CHECK(Algo::is_sorted(a.begin(), a.end()));
    Array<int> empty;
    empty.sort(); // no crash
    RGT_CHECK(empty.size() == 0);
  }

  RGT_CASE(array_sort, strings_and_comparator) {
    Array<String> s;
    s.push_back("pear"); s.push_back("apple"); s.push_back("fig");
    s.sort();
    RGT_CHECK(s[0] == "apple" && s[2] == "pear");
    Array<int> d;
    d.push_back(1); d.push_back(3); d.push_back(2);
    d.sort([](int x, int y) { return x > y; });
    RGT_CHECK(d[0] == 3 && d[2] == 1);
  }

  // ---- meta_writer -----------------------------------------------------

  RGT_CASE(meta_writer, roundtrip_kinds) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "title = demo\n"
      "[video]\n"
      "fullscreen = true\n"
      "width = 1280\n"
      "gamma = 2.2\n"
      "name = \"my window\"\n"
      "tags = [a, \"b c\", 3]\n")));
    String text = Meta::write_config(p.config());
    Meta::Meta_Parser q;
    RGT_REQUIRE(q.parse(text));
    const Meta::Config& c = q.config();
    RGT_CHECK(c.get_string("", "title") == "demo");
    RGT_CHECK(c.get_bool("video", "fullscreen") == true);
    RGT_CHECK(c.get_number("video", "width") == 1280);
    RGT_CHECK(c.get_number("video", "gamma") == 2.2);
    RGT_CHECK(c.get_string("video", "name") == "my window");
    const Meta::Value* tags = c.find("video", "tags");
    RGT_REQUIRE(tags != nullptr && tags->kind == Meta::Value::Kind::List);
    RGT_CHECK(tags->items.size() == 3 && tags->items[1] == "b c");
  }

  RGT_CASE(meta_writer, ambiguous_strings_quoted) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String(
      "a = \"true\"\n"
      "b = \"42\"\n"
      "c = \"\"\n"
      "d = \"has space\"\n"
      "e = \"line\\nbreak\"\n"
      "f = \"quote\\\"and\\\\slash\"\n")));
    String text = Meta::write_config(p.config());
    Meta::Meta_Parser q;
    RGT_REQUIRE(q.parse(text));
    const Meta::Config& c = q.config();
    // kinds must survive: quoted "true"/"42" stay strings, not bool/number
    RGT_CHECK(c.find("", "a")->kind == Meta::Value::Kind::String);
    RGT_CHECK(c.get_string("", "a") == "true");
    RGT_CHECK(c.find("", "b")->kind == Meta::Value::Kind::String);
    RGT_CHECK(c.get_string("", "b") == "42");
    RGT_CHECK(c.get_string("", "c").empty());
    RGT_CHECK(c.get_string("", "d") == "has space");
    RGT_CHECK(c.get_string("", "e") == "line\nbreak");
    RGT_CHECK(c.get_string("", "f") == "quote\"and\\slash");
  }

  RGT_CASE(meta_writer, file_roundtrip) {
    Meta::Meta_Parser p;
    RGT_REQUIRE(p.parse(String("[mod.hello]\npath = lib/hello.so\nenabled = true\n")));
    String path(".rgk_tmp/meta_written.ini");
    WriteTextFile(path, Meta::write_config(p.config()));
    Meta::Meta_Parser q;
    RGT_REQUIRE(q.parse_file(path));
    RGT_CHECK(q.config().get_string("mod.hello", "path") == "lib/hello.so");
    RGT_CHECK(q.config().get_bool("mod.hello", "enabled") == true);
  }

} // namespace Rinegine::Kernel::Tests