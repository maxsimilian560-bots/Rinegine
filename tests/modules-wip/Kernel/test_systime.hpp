#pragma once
/**
 * @file
 * @brief Tests for SysTime (include/defined.hpp, src/defined.hpp).
 */

namespace RGT_SysTime {
  inline bool AllDigits(const String& s) {
    if (s.size() == 0) return false;
    for (size_t i = 0; i < s.size(); ++i)
      if (s[i] < '0' || s[i] > '9') return false;
    return true;
  }
  inline int Num(const String& s) { return static_cast<int>(strtol(s.c_str(), nullptr, 10)); }
}

RGT_CASE(systime, year) {
  SysTime::update();
  String y = SysTime::Year();
  RGT_CHECK(y.size() == 4);
  RGT_CHECK(RGT_SysTime::AllDigits(y));
  RGT_CHECK(RGT_SysTime::Num(y) >= 2024);
}

RGT_CASE(systime, month_day) {
  SysTime::update();
  String m = SysTime::Month();
  String d = SysTime::Day();
  RGT_CHECK(m.size() == 2); // zero-padded
  RGT_CHECK(RGT_SysTime::AllDigits(m));
  RGT_CHECK(RGT_SysTime::Num(m) >= 1 && RGT_SysTime::Num(m) <= 12);
  RGT_CHECK(d.size() == 2);
  RGT_CHECK(RGT_SysTime::Num(d) >= 1 && RGT_SysTime::Num(d) <= 31);
}

RGT_CASE(systime, time_of_day) {
  SysTime::update();
  String h = SysTime::Hour();
  String mi = SysTime::Minute();
  String s = SysTime::Second();
  RGT_CHECK(h.size() == 2);
  RGT_CHECK(mi.size() == 2);
  RGT_CHECK(s.size() == 2);
  RGT_CHECK(RGT_SysTime::Num(h) >= 0 && RGT_SysTime::Num(h) <= 23);
  RGT_CHECK(RGT_SysTime::Num(mi) >= 0 && RGT_SysTime::Num(mi) <= 59);
  RGT_CHECK(RGT_SysTime::Num(s) >= 0 && RGT_SysTime::Num(s) <= 60); // leap second
}

RGT_CASE(systime, milliseconds) {
  SysTime::update();
  String ms = SysTime::Milliseconds();
  RGT_CHECK(ms.size() == 3); // always 3 digits, zero-padded
  RGT_CHECK(RGT_SysTime::AllDigits(ms));
  RGT_CHECK(RGT_SysTime::Num(ms) >= 0 && RGT_SysTime::Num(ms) <= 999);
}

RGT_CASE(systime, day_of_week) {
  SysTime::update();
  String dw = SysTime::DayOfWeek();
  RGT_CHECK(RGT_SysTime::AllDigits(dw));
  RGT_CHECK(RGT_SysTime::Num(dw) >= 0 && RGT_SysTime::Num(dw) <= 6);
}

RGT_CASE(systime, snake_aliases) {
  SysTime::update();
  RGT_CHECK(SysTime::year() == SysTime::Year());
  RGT_CHECK(SysTime::month() == SysTime::Month());
  RGT_CHECK(SysTime::day() == SysTime::Day());
  RGT_CHECK(SysTime::day_of_week() == SysTime::DayOfWeek());
  RGT_CHECK(SysTime::hour() == SysTime::Hour());
  RGT_CHECK(SysTime::minute() == SysTime::Minute());
  RGT_CHECK(SysTime::second() == SysTime::Second());
  RGT_CHECK(SysTime::milliseconds() == SysTime::Milliseconds());
}
