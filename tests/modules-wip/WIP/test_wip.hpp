/**
 * @file
 * @brief Тесты WIP-песочницы: V1 (safe head+tail allocator + array),
 * V2 (bump allocator + array), stream-слой (File/Console).
 */

namespace {
  namespace K = Rinegine::Kernel;
  namespace V1 = Rinegine::WIP::V1;
  namespace V2 = Rinegine::WIP::V2;
  namespace W = Rinegine::WIP;
}

// --- V1 allocator (safe, head+tail) ---

RWT_CASE(v1_alloc, allocate_check) {
  V1::Allocator& a = V1::Allocator::GetDefault();
  RWT_CHECK(&a == &V1::Allocator::get_default());
  uint8_t* p = a.allocate(128);
  RWT_REQUIRE(p != nullptr);
  RWT_CHECK(a.check(p));
  RWT_CHECK(a.head_ok(p));
  RWT_CHECK(a.tail_ok(p));
  RWT_CHECK(a.data_size(p) >= 128);
  for (size_t i = 0; i < 128; ++i) p[i] = static_cast<uint8_t>(i);
  for (size_t i = 0; i < 128; ++i) RWT_CHECK(p[i] == static_cast<uint8_t>(i));
  RWT_CHECK(a.check(p));
  a.deallocate(p);
  a.deallocate(nullptr);
}

RWT_CASE(v1_alloc, tail_overrun) {
  V1::Allocator& a = V1::Allocator::GetDefault();
  uint8_t* p = a.allocate(64);
  RWT_REQUIRE(p != nullptr);
  const size_t cap = a.data_size(p);
  p[cap] = 0xFF; // запись за пределы данных — в хвост
  RWT_CHECK(a.head_ok(p));
  RWT_CHECK(!a.tail_ok(p));
  RWT_CHECK(!a.check(p));
  a.deallocate(p);
}

RWT_CASE(v1_alloc, head_corruption) {
  V1::Allocator& a = V1::Allocator::GetDefault();
  uint8_t* p = a.allocate(64);
  RWT_REQUIRE(p != nullptr);
  uint8_t* head = p - sizeof(K::MEM_HEAD);
  head[0] = 0x00;
  RWT_CHECK(!a.head_ok(p));
  RWT_CHECK(!a.check(p));
  a.deallocate(p);
}

RWT_CASE(v1_alloc, reallocate_preserves) {
  V1::Allocator& a = V1::Allocator::GetDefault();
  uint8_t* p = a.allocate(64);
  RWT_REQUIRE(p != nullptr);
  for (size_t i = 0; i < 64; ++i) p[i] = static_cast<uint8_t>(i + 1);
  uint8_t* q = a.reallocate(p, 256);
  RWT_REQUIRE(q != nullptr);
  RWT_CHECK(a.check(q));
  for (size_t i = 0; i < 64; ++i) RWT_CHECK(q[i] == static_cast<uint8_t>(i + 1));
  a.deallocate(q);
}

RWT_CASE(v1_alloc, zero_alloc) {
  V1::Allocator& a = V1::Allocator::GetDefault();
  RWT_CHECK(a.allocate(0) == nullptr);
  RWT_CHECK(!a.check(nullptr));
}

// --- V1 array ---

RWT_CASE(v1_array, push_back) {
  V1::Array<int> arr;
  for (int i = 0; i < 100; ++i) arr.push_back(i * 2);
  RWT_CHECK(arr.size() == 100);
  for (int i = 0; i < 100; ++i) RWT_CHECK(arr[i] == i * 2);
  arr.clear();
  RWT_CHECK(arr.empty());
}

RWT_CASE(v1_array, resize) {
  V1::Array<int> arr;
  arr.resize(50);
  RWT_CHECK(arr.size() == 50);
  for (size_t i = 0; i < 50; ++i) RWT_CHECK(arr[i] == 0);
  arr[10] = 7;
  arr.resize(80);
  RWT_CHECK(arr[10] == 7);
  RWT_CHECK(arr[60] == 0);
}

// --- V2 allocator (bump) ---

RWT_CASE(v2_alloc, bump) {
  V2::Allocator a;
  RWT_REQUIRE(a.init(64 * 1024));
  uint8_t* p1 = a.allocate(64);
  uint8_t* p2 = a.allocate(64);
  RWT_REQUIRE(p1 != nullptr);
  RWT_REQUIRE(p2 != nullptr);
  RWT_CHECK(p1 != p2);
  RWT_CHECK(a.used() == 128); // cache-line aligned
  p1[0] = 1; p2[0] = 2;
  RWT_CHECK(p1[0] == 1 && p2[0] == 2);
  a.reset();
  RWT_CHECK(a.used() == 0);
}

RWT_CASE(v2_alloc, exhaust) {
  V2::Allocator a;
  RWT_REQUIRE(a.init(4096));
  uint8_t* p = a.allocate(8192); // больше пула
  RWT_CHECK(p == nullptr);
}

// --- V2 array ---

RWT_CASE(v2_array, push_back) {
  V2::Allocator a;
  RWT_REQUIRE(a.init(1024 * 1024));
  V2::Array<int> arr(a);
  for (int i = 0; i < 100; ++i) arr.push_back(i + 1);
  RWT_CHECK(arr.size() == 100);
  for (int i = 0; i < 100; ++i) RWT_CHECK(arr[i] == i + 1);
  arr.resize(150);
  RWT_CHECK(arr.size() == 150);
  RWT_CHECK(arr[120] == 0);
}

// --- stream layer ---

RWT_CASE(stream, file_roundtrip) {
  const K::String path = "/tmp/rg_wip_stream_test.bin";
  W::Stream s = W::File::open(path.c_str(),
    W::File::FLAG::WRITE | W::File::FLAG::CREATE |
    W::File::FLAG::TRUNC | W::File::FLAG::BINARY);
  RWT_REQUIRE(!K::Flags::has(s.flags, W::STREAM_ERROR));
  const char data[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
  W::StreamResult w = W::File::write_raw(s.handle, data, 8);
  RWT_CHECK(w.ok() && w.bytes == 8);
  W::File::close(s.handle);

  W::Stream r = W::File::open(path.c_str(),
    W::File::FLAG::READ | W::File::FLAG::BINARY);
  RWT_REQUIRE(!K::Flags::has(r.flags, W::STREAM_ERROR));
  char buf[8] = { 0 };
  W::StreamResult rd = W::File::read_raw(r.handle, buf, 8);
  RWT_CHECK(rd.ok() && rd.bytes == 8);
  bool eq = true;
  for (int i = 0; i < 8; ++i) if (buf[i] != data[i]) eq = false;
  RWT_CHECK(eq);
  RWT_CHECK(W::File::size(r.handle) == 8);
  W::File::close(r.handle);
}

RWT_CASE(stream, console_streams) {
  W::Stream out = W::Console::stdout_stream();
  RWT_CHECK(K::Flags::has(out.flags, W::STREAM_WRITABLE));
  W::Stream in = W::Console::stdin_stream();
  RWT_CHECK(K::Flags::has(in.flags, W::STREAM_READABLE));
}