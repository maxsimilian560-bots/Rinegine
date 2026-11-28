#pragma once
/**
 * @file
 * @brief Tests for File streams (include/fstream.hpp) against real files.
 */

RGT_CASE(fstream, create_write_read) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/fstream_rw.txt");

  Stream w = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  RGT_REQUIRE(!Flags::has(w.flags, STREAM_ERROR));
  RGT_CHECK(Flags::has(w.flags, STREAM_WRITABLE));
  StreamResult wr = w.write("hello", 5);
  RGT_CHECK(wr.ok());
  RGT_CHECK(wr.bytes == 5);
  RGT_CHECK(w.tell() == 5);
  RGT_CHECK(w.size() == 5);
  RGT_CHECK(w.close_stream().ok());

  Stream r = File::open(path.c_str(), static_cast<uint32_t>(File::FLAG::READ));
  RGT_REQUIRE(!Flags::has(r.flags, STREAM_ERROR));
  RGT_CHECK(Flags::has(r.flags, STREAM_READABLE));
  char out[8] = {};
  StreamResult rd = r.read(out, 5);
  RGT_CHECK(rd.ok());
  RGT_CHECK(rd.bytes == 5);
  RGT_CHECK(std::strncmp(out, "hello", 5) == 0);
  RGT_CHECK(r.close_stream().ok());
}

RGT_CASE(fstream, truncate) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/fstream_trunc.txt");
  Stream w = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::CREATE);
  RGT_REQUIRE(!Flags::has(w.flags, STREAM_ERROR));
  w.write("long-content", 12);
  w.close_stream();

  Stream t = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::TRUNC);
  RGT_REQUIRE(!Flags::has(t.flags, STREAM_ERROR));
  t.write("short", 5);
  RGT_CHECK(t.size() == 5);
  t.close_stream();
  RGT_CHECK(FileLoad(path) == "short");
}

RGT_CASE(fstream, append) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/fstream_append.txt");
  Stream w = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  RGT_REQUIRE(!Flags::has(w.flags, STREAM_ERROR));
  w.write("base", 4);
  w.close_stream();

  Stream a = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::APPEND);
  RGT_REQUIRE(!Flags::has(a.flags, STREAM_ERROR));
  a.write("+tail", 5);
  a.close_stream();
  RGT_CHECK(FileLoad(path) == "base+tail");
}

RGT_CASE(fstream, seek_tell) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/fstream_seek.txt");
  Stream w = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  RGT_REQUIRE(!Flags::has(w.flags, STREAM_ERROR));
  w.write("abcdef", 6);
  RGT_CHECK(w.seek(2, 0).ok());
  RGT_CHECK(w.tell() == 2);
  w.write("XY", 2); // overwrites middle
  w.close_stream();
  RGT_CHECK(FileLoad(path) == "abXYef");
}

RGT_CASE(fstream, open_missing) {
  Stream s = File::open(".rgk_tmp/definitely_missing_file.txt",
    static_cast<uint32_t>(File::FLAG::READ));
  RGT_CHECK(Flags::has(s.flags, STREAM_ERROR));
  char out[1];
  StreamResult r = s.read(out, 1);
  RGT_CHECK(!r.ok());
}

RGT_CASE(fstream, read_only_write_fails) {
  CreateFolder(String(".rgk_tmp"));
  String path(".rgk_tmp/fstream_ro.txt");
  Stream w = File::open(path.c_str(),
    File::FLAG::WRITE | File::FLAG::CREATE | File::FLAG::TRUNC);
  RGT_REQUIRE(!Flags::has(w.flags, STREAM_ERROR));
  w.write("data", 4);
  w.close_stream();

  Stream r = File::open(path.c_str(), static_cast<uint32_t>(File::FLAG::READ));
  RGT_REQUIRE(!Flags::has(r.flags, STREAM_ERROR));
  StreamResult wr = r.write("x", 1);
  RGT_CHECK(!wr.ok());
  RGT_CHECK(Flags::has(r.flags, STREAM_ERROR));
  r.close_stream();
}

RGT_CASE(fstream, flag_ops) {
  uint32_t f = File::FLAG::READ | File::FLAG::WRITE;
  RGT_CHECK((f & File::FLAG::READ) != 0);
  RGT_CHECK((f & File::FLAG::CREATE) == 0);
  f |= static_cast<uint32_t>(File::FLAG::CREATE);
  RGT_CHECK((f & File::FLAG::CREATE) != 0);
  File::FLAG g = File::FLAG::APPEND;
  g |= File::FLAG::BINARY;
  RGT_CHECK((g & File::FLAG::APPEND) != 0);
  RGT_CHECK((g & File::FLAG::BINARY) != 0);
}
