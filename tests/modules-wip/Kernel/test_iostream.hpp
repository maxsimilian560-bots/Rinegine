#pragma once
/**
 * @file
 * @brief Tests for IOstream standard stream wrappers (include/iostream.hpp).
 */

RGT_CASE(iostream, stdout_write) {
  Tests::StdoutCapture cap(String(".rgk_tmp/iostream_out.txt"));
  Stream s = IOstream::stdout_stream();
  RGT_CHECK(Flags::has(s.flags, STREAM_WRITABLE));
  RGT_CHECK(!Flags::has(s.flags, STREAM_READABLE));
  StreamResult r = s.write("stdout-marker\n", 14);
  RGT_CHECK(r.ok());
  RGT_CHECK(r.bytes == 14);
  String out = cap.finish();
  RGT_CHECK(out == "stdout-marker\n");
}

RGT_CASE(iostream, stderr_write) {
  // redirect stderr (fd 2) the same way the harness captures stdout
  CreateFolder(String(".rgk_tmp"));
  rg_cout.flush();
  std::fflush(stderr);
  int saved = dup(2);
  std::freopen(".rgk_tmp/iostream_err.txt", "w", stderr);
  Stream s = IOstream::stderr_stream();
  StreamResult r = s.write("stderr-marker\n", 14);
  std::fflush(stderr);
  dup2(saved, 2);
  close(saved);
  RGT_CHECK(r.ok());
  RGT_CHECK(r.bytes == 14);
  String out = FileLoad(String(".rgk_tmp/iostream_err.txt"));
  RGT_CHECK(out == "stderr-marker\n");
}

RGT_CASE(iostream, stdin_readonly) {
  Stream s = IOstream::stdin_stream();
  RGT_CHECK(Flags::has(s.flags, STREAM_READABLE));
  RGT_CHECK(!Flags::has(s.flags, STREAM_WRITABLE));
  // writing to a read-only stream must fail without touching the fd
  StreamResult r = s.write("x", 1);
  RGT_CHECK(!r.ok());
  RGT_CHECK(Flags::has(s.flags, STREAM_ERROR));
}

RGT_CASE(iostream, ops_close) {
  RGT_CHECK(IOstream::ops.close(IOstream::get_stdout_handle()) == 0);
  RGT_CHECK(IOstream::ops.seek == nullptr);
  RGT_CHECK(IOstream::ops.tell == nullptr);
  RGT_CHECK(IOstream::ops.size == nullptr);
}
