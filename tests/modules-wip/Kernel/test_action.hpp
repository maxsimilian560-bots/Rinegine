#pragma once
/**
 * @file
 * @brief Tests for the own type-erased callable Action
 * (include/defined.hpp): invoke, captures, move-only semantics,
 * exception propagation, TryCatch success path. No std.
 */

static_assert(!Util::is_copy_constructible_v<Rinegine::Action>);
static_assert(!Util::is_copy_assignable_v<Rinegine::Action>);

RGT_CASE(action, invoke_lambda) {
  int counter = 0;
  Rinegine::Action a([&counter] { counter += 5; });
  a();
  a();
  RGT_CHECK(counter == 10);
}

RGT_CASE(action, capture_by_value) {
  struct Payload { int x; int y; };
  Payload p{ 3, 4 };
  int sum = 0;
  Rinegine::Action a([p, &sum] { sum = p.x + p.y; });
  p.x = 100; // captured by value: unaffected
  a();
  RGT_CHECK(sum == 7);
}

RGT_CASE(action, move_ctor) {
  int counter = 0;
  Rinegine::Action a([&counter] { counter += 1; });
  Rinegine::Action b(Util::move(a));
  b();
  RGT_CHECK(counter == 1);
}

RGT_CASE(action, move_assign) {
  int counter = 0;
  Rinegine::Action a([&counter] { counter += 1; });
  Rinegine::Action b([&counter] { counter += 10; });
  b = Util::move(a);
  b();
  RGT_CHECK(counter == 1);
}

RGT_CASE(action, default_empty) {
  Rinegine::Action a;
  RGT_CHECK(a.Empty());
  RGT_CHECK(!static_cast<bool>(a));
  Rinegine::Action b(Util::move(a));
  RGT_CHECK(b.Empty()); // moving an empty Action stays empty, no crash
  RGT_CHECK(a.Empty());
  int v = 0;
  b = Rinegine::Action([&v] { v = 1; });
  RGT_CHECK(!b.Empty());
  b();
  RGT_CHECK(v == 1);
}

RGT_CASE(action, throw_propagates) {
  Rinegine::Action a([] { throw 42; });
  bool caught = false;
  try {
    a();
  }
  catch (int e) {
    caught = (e == 42);
  }
  RGT_CHECK(caught);
}

RGT_CASE(action, trycatch_success) {
  int counter = 0;
  int rc = TryCatch(Rinegine::Action([&counter] { counter = 9; }));
  RGT_CHECK(rc == 0);
  RGT_CHECK(counter == 9);
}

RGT_CASE(action, functor_object) {
  struct Functor {
    int* out;
    void operator()() { *out = 77; }
  };
  int v = 0;
  Rinegine::Action a(Functor{ &v });
  a();
  RGT_CHECK(v == 77);
}
