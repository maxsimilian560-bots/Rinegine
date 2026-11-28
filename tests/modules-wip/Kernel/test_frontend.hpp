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
