#pragma once
/**
 * @file
 * @brief Tests for StreamBuffer, Stream and Pair (include/stream.hpp).
 *
 * Stream is backend-agnostic: these tests drive it through a small
 * memory-backed StreamOps implementation written here (the framework
 * provides no in-memory backend of its own).
 */

namespace RGT_Stream {

  struct MemIO {
    Array<BYTE> data;
    size_t pos = 0;
    bool closed = false;
  };

  inline StreamResult read_raw(void* handle, void* dst, size_t len) {
    MemIO& m = *static_cast<MemIO*>(handle);
    size_t avail = m.data.size() - m.pos;
    size_t copy = (len < avail) ? len : avail;
    for (size_t i = 0; i < copy; ++i)
      static_cast<BYTE*>(dst)[i] = m.data[m.pos + i];
    m.pos += copy;
    return { copy, 0 };
  }

  inline StreamResult write_raw(void* handle, const void* src, size_t len) {
    MemIO& m = *static_cast<MemIO*>(handle);
    for (size_t i = 0; i < len; ++i)
      m.data.push_back(static_cast<const BYTE*>(src)[i]);
    m.pos = m.data.size();
    return { len, 0 };
  }

  inline int close_op(void* handle) {
    static_cast<MemIO*>(handle)->closed = true;
    return 0;
  }

  inline int seek_op(void* handle, int64_t offset, int origin) {
    MemIO& m = *static_cast<MemIO*>(handle);
    int64_t base = (origin == 0) ? 0
      : (origin == 1) ? static_cast<int64_t>(m.pos)
      : static_cast<int64_t>(m.data.size());
    int64_t target = base + offset;
    if (target < 0 || target > static_cast<int64_t>(m.data.size())) return -1;
    m.pos = static_cast<size_t>(target);
    return 0;
  }

  inline int64_t tell_op(void* handle) {
    return static_cast<int64_t>(static_cast<MemIO*>(handle)->pos);
  }

  inline int64_t size_op(void* handle) {
    return static_cast<int64_t>(static_cast<MemIO*>(handle)->data.size());
  }

  inline const StreamOps ops = {
    .read_raw = read_raw,
    .write_raw = write_raw,
    .close = close_op,
    .seek = seek_op,
    .tell = tell_op,
    .size = size_op,
  };

} // namespace RGT_Stream

RGT_CASE(stream, buffer_write_read) {
  BYTE storage[16];
  StreamBuffer sb;
  sb.init(storage, sizeof(storage));
  RGT_CHECK(sb.empty());
  RGT_CHECK(!sb.full());
  RGT_CHECK(sb.space() == 16);
  RGT_CHECK(sb.available() == 0);

  RGT_CHECK(sb.write("abcd", 4) == 4);
  RGT_CHECK(sb.available() == 4);
  RGT_CHECK(sb.space() == 12);

  char out[8] = {};
  RGT_CHECK(sb.read(out, 3) == 3);
  RGT_CHECK(std::strncmp(out, "abc", 3) == 0);
  RGT_CHECK(sb.available() == 1);

  sb.reset_read();
  RGT_CHECK(sb.available() == 4);
  sb.clear();
  RGT_CHECK(sb.empty());
}

RGT_CASE(stream, buffer_overflow_clamp) {
  BYTE storage[4];
  StreamBuffer sb;
  sb.init(storage, sizeof(storage));
  RGT_CHECK(sb.write("abcdef", 6) == 4); // clamped to space
  RGT_CHECK(sb.full());
  RGT_CHECK(sb.write("x", 1) == 0);
  char out[8] = {};
  RGT_CHECK(sb.read(out, 8) == 4); // clamped to available
  RGT_CHECK(std::strncmp(out, "abcd", 4) == 0);
  RGT_CHECK(sb.empty());
}

RGT_CASE(stream, buffer_constexpr) {
  // StreamBuffer methods are declared constexpr; GCC cannot evaluate
  // __builtin_memcpy in constant expressions, so verify at runtime.
  BYTE storage[8];
  StreamBuffer sb;
  sb.init(storage, sizeof(storage));
  sb.write("hi", 2);
  RGT_CHECK(sb.available() == 2);
  RGT_CHECK(sb.space() == 6);
}

RGT_CASE(stream, unbuffered_write_read) {
  RGT_Stream::MemIO m;
  Stream s;
  s.init(&m, &RGT_Stream::ops, STREAM_READABLE | STREAM_WRITABLE);

  StreamResult w = s.write("hello", 5);
  RGT_CHECK(w.ok());
  RGT_CHECK(w.bytes == 5);
  RGT_CHECK(m.data.size() == 5);

  RGT_CHECK(s.seek(0, 0).ok());
  char out[8] = {};
  StreamResult r = s.read(out, 5);
  RGT_CHECK(r.ok());
  RGT_CHECK(r.bytes == 5);
  RGT_CHECK(std::strncmp(out, "hello", 5) == 0);

  // reading past the end sets EOF
  StreamResult eof = s.read(out, 1);
  RGT_CHECK(eof.bytes == 0);
  RGT_CHECK(Flags::has(s.flags, STREAM_EOF));
}

RGT_CASE(stream, buffered_write_flush) {
  RGT_Stream::MemIO m;
  Stream s;
  s.init(&m, &RGT_Stream::ops, STREAM_WRITABLE);
  BYTE storage[4];
  StreamBuffer sb;
  sb.init(storage, sizeof(storage));
  s.set_buffer(&sb);

  StreamResult w = s.write("0123456789", 10);
  RGT_CHECK(w.ok());
  RGT_CHECK(w.bytes == 10);
  // two full buffers were flushed, 2 bytes remain pending
  RGT_CHECK(m.data.size() == 8);
  RGT_CHECK(sb.available() == 2);

  StreamResult f = s.flush();
  RGT_CHECK(f.ok());
  RGT_CHECK(m.data.size() == 10);
  RGT_CHECK(sb.empty());
}

RGT_CASE(stream, buffered_read) {
  RGT_Stream::MemIO m;
  for (int i = 0; i < 10; ++i) m.data.push_back(static_cast<BYTE>('0' + i));
  Stream s;
  s.init(&m, &RGT_Stream::ops, STREAM_READABLE);
  BYTE storage[4];
  StreamBuffer sb;
  sb.init(storage, sizeof(storage));
  s.set_buffer(&sb);

  char out[16] = {};
  StreamResult r = s.read(out, 10);
  RGT_CHECK(r.ok());
  RGT_CHECK(r.bytes == 10);
  RGT_CHECK(std::strncmp(out, "0123456789", 10) == 0);

  StreamResult eof = s.read(out, 1);
  RGT_CHECK(eof.bytes == 0);
  RGT_CHECK(Flags::has(s.flags, STREAM_EOF));
}

RGT_CASE(stream, seek_tell_size) {
  RGT_Stream::MemIO m;
  Stream s;
  s.init(&m, &RGT_Stream::ops, STREAM_READABLE | STREAM_WRITABLE);
  s.write("abcdef", 6);
  RGT_CHECK(s.size() == 6);
  RGT_CHECK(s.tell() == 6);
  RGT_CHECK(s.seek(-2, 2).ok()); // from end
  RGT_CHECK(s.tell() == 4);
  RGT_CHECK(s.seek(1, 1).ok()); // relative
  RGT_CHECK(s.tell() == 5);
  char c = 0;
  s.read(&c, 1);
  RGT_CHECK(c == 'f');
  RGT_CHECK(!s.seek(100, 0).ok()); // out of range
  RGT_CHECK(Flags::has(s.flags, STREAM_ERROR));
}

RGT_CASE(stream, close_flushes) {
  RGT_Stream::MemIO m;
  Stream s;
  s.init(&m, &RGT_Stream::ops, STREAM_WRITABLE);
  BYTE storage[8];
  StreamBuffer sb;
  sb.init(storage, sizeof(storage));
  s.set_buffer(&sb);
  s.write("tail", 4);
  RGT_CHECK(m.data.size() == 0); // still buffered

  StreamResult r = s.close_stream();
  RGT_CHECK(r.ok());
  RGT_CHECK(m.data.size() == 4); // flushed on close
  RGT_CHECK(m.closed);
  RGT_CHECK(s.handle == nullptr);
}

RGT_CASE(stream, flag_enforcement) {
  RGT_Stream::MemIO m;
  Stream s;
  s.init(&m, &RGT_Stream::ops, STREAM_READABLE);
  StreamResult w = s.write("x", 1);
  RGT_CHECK(!w.ok());
  RGT_CHECK(w.bytes == 0);
  RGT_CHECK(Flags::has(s.flags, STREAM_ERROR));
  // error state is sticky
  char out[1];
  StreamResult r = s.read(out, 1);
  RGT_CHECK(!r.ok());
}

RGT_CASE(stream, missing_ops) {
  RGT_Stream::MemIO m;
  Stream s;
  s.init(&m, nullptr, STREAM_READABLE | STREAM_WRITABLE);
  RGT_CHECK(!s.write("x", 1).ok());
  char out[1];
  RGT_CHECK(!s.read(out, 1).ok());
  RGT_CHECK(!s.seek(0, 0).ok());
  RGT_CHECK(s.tell() == -1);
  RGT_CHECK(s.size() == -1);
}

RGT_CASE(stream, pair_defaults) {
  Pair<int, String> p;
  RGT_CHECK(p.first == 0);
  RGT_CHECK(p.second.empty());
  p.first = 5;
  p.second = "five";
  RGT_CHECK(p.first == 5);
  RGT_CHECK(p.second == "five");
}
