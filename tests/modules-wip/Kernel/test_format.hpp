#pragma once
/**
 * @file
 * @brief Тесты собственного формат-движка Kernel::FormatToN/Buffer
 * (замена std-format): {} / {:d} / {:#x}, escape, truncation.
 */

RGT_CASE(format, decimal) {
  Buffer<64> a("{:d}", 42);
  RGT_CHECK(String(a.c_str()) == "42");
  Buffer<64> b("{:d}", -123);
  RGT_CHECK(String(b.c_str()) == "-123");
  Buffer<64> c("{}", 0);
  RGT_CHECK(String(c.c_str()) == "0");
}

RGT_CASE(format, hex) {
  Buffer<64> a("{:#x}", 255);
  RGT_CHECK(String(a.c_str()) == "0xff");
  Buffer<64> b("{:#x}", 0);
  RGT_CHECK(String(b.c_str()) == "0x0");
  Buffer<64> c("{:x}", 4096);
  RGT_CHECK(String(c.c_str()) == "1000");
}

RGT_CASE(format, plain_and_string) {
  Buffer<64> a("{}", 100);
  RGT_CHECK(String(a.c_str()) == "100");
  Buffer<64> b("{}", "hi");
  RGT_CHECK(String(b.c_str()) == "hi");
  Buffer<64> c("{}", String("world"));
  RGT_CHECK(String(c.c_str()) == "world");
}

RGT_CASE(format, mixed) {
  Buffer<128> a("a={:d} b={:#x} c={}", 1, 255, "x");
  RGT_CHECK(String(a.c_str()) == "a=1 b=0xff c=x");
}

RGT_CASE(format, escape) {
  Buffer<64> a("{{}}");
  RGT_CHECK(String(a.c_str()) == "{}");
  Buffer<64> b("{{{}}}", 5);
  RGT_CHECK(String(b.c_str()) == "{5}");
}

RGT_CASE(format, bool_char) {
  Buffer<64> a("{} {}", true, 'A');
  RGT_CHECK(String(a.c_str()) == "true A");
  Buffer<64> b("{}", false);
  RGT_CHECK(String(b.c_str()) == "false");
}

RGT_CASE(format, float) {
  Buffer<64> a("{}", 0.5);
  RGT_CHECK(String(a.c_str()) == "0.5");
}

RGT_CASE(format, large_uint) {
  Buffer<64> a("{}", static_cast<uint64_t>(18446744073709551615ULL));
  RGT_CHECK(String(a.c_str()) == "18446744073709551615");
}

RGT_CASE(format, truncation) {
  Buffer<8> a("{}", "abcdefghij");
  RGT_CHECK(a.size() <= 7);
  RGT_CHECK(a.c_str()[a.size()] == '\0');
  Buffer<8> b("{:d}", 123456789);
  RGT_CHECK(b.size() <= 7);
}

RGT_CASE(format, format_to_n_direct) {
  char buf[32];
  const size_t n = FormatToN(buf, sizeof(buf), "x={:d}", 7);
  buf[n] = 0;
  RGT_CHECK(n == 3);
  RGT_CHECK(String(buf) == "x=7");
}

// --- Прямые тесты внутренностей Fmt ---

RGT_CASE(format, fmt_write_uint) {
  char buf[32];
  char* e = Fmt::WriteUInt(buf, buf + sizeof(buf), 255, 10, false);
  *e = 0; RGT_CHECK(String(buf) == "255");
  e = Fmt::WriteUInt(buf, buf + sizeof(buf), 255, 16, true);
  *e = 0; RGT_CHECK(String(buf) == "0xff");
  e = Fmt::WriteUInt(buf, buf + sizeof(buf), 0, 10, false);
  *e = 0; RGT_CHECK(String(buf) == "0");
  // усечение: буфер на 3 байта
  e = Fmt::WriteUInt(buf, buf + 3, 123456, 10, false);
  RGT_CHECK(e == buf + 3);
  RGT_CHECK(buf[0] == '1' && buf[1] == '2' && buf[2] == '3');
}

RGT_CASE(format, fmt_write_int) {
  char buf[32];
  char* e = Fmt::WriteInt(buf, buf + sizeof(buf), -42, 10, false);
  *e = 0; RGT_CHECK(String(buf) == "-42");
  e = Fmt::WriteInt(buf, buf + sizeof(buf), 255, 16, true);
  *e = 0; RGT_CHECK(String(buf) == "0xff");
  e = Fmt::WriteInt(buf, buf + sizeof(buf), 7, 10, false);
  *e = 0; RGT_CHECK(String(buf) == "7");
}

RGT_CASE(format, fmt_parse_spec) {
  Fmt::Spec d = Fmt::ParseSpec("d", "d" + 1);
  RGT_CHECK(d.base == 10 && !d.prefix);
  const char* hx = "#x";
  Fmt::Spec h = Fmt::ParseSpec(hx, hx + 2);
  RGT_CHECK(h.base == 16 && h.prefix);
  const char* x = "x";
  Fmt::Spec p = Fmt::ParseSpec(x, x + 1);
  RGT_CHECK(p.base == 16 && !p.prefix);
  Fmt::Spec def; // значения по умолчанию
  RGT_CHECK(def.base == 10 && !def.prefix);
}

RGT_CASE(format, fmt_arg_types) {
  char buf[64];
  Fmt::Spec sp;
  char* e = Fmt::Arg(buf, buf + sizeof(buf), true, sp);
  *e = 0; RGT_CHECK(String(buf) == "true");
  e = Fmt::Arg(buf, buf + sizeof(buf), 'Z', sp);
  *e = 0; RGT_CHECK(String(buf) == "Z");
  e = Fmt::Arg(buf, buf + sizeof(buf), static_cast<const char*>(nullptr), sp);
  *e = 0; RGT_CHECK(String(buf) == "(null)");
  e = Fmt::Arg(buf, buf + sizeof(buf), String("str"), sp);
  *e = 0; RGT_CHECK(String(buf) == "str");
  e = Fmt::Arg(buf, buf + sizeof(buf), 1.5, sp);
  *e = 0; RGT_CHECK(String(buf) == "1.5");
}

RGT_CASE(format, fmt_emit_escape_unclosed) {
  char buf[32];
  char* e = Fmt::Emit(buf, buf + sizeof(buf), "a{{b}}c");
  *e = 0; RGT_CHECK(String(buf) == "a{b}c");
  // незакрытое поле копируется как есть
  e = Fmt::Emit(buf, buf + sizeof(buf), "x{y", 5);
  *e = 0; RGT_CHECK(String(buf) == "x{y");
  // несколько аргументов
  e = Fmt::Emit(buf, buf + sizeof(buf), "{}-{}", 1, 2);
  *e = 0; RGT_CHECK(String(buf) == "1-2");
}