#pragma once
// The same clock in both translation units. Seconds suffice for these bounds.
namespace base {
inline int clock_seconds = 1;
inline int Seconds(int n) { return n; }
inline int Minutes(int n) { return 60 * n; }
struct TimeTicks {
  int value = 0;
  static TimeTicks Now() { return {clock_seconds}; }
  bool is_null() const { return value == 0; }
  int operator-(TimeTicks b) const { return value - b.value; }
  TimeTicks operator+(int n) const { return {value + n}; }
  bool operator>=(TimeTicks b) const { return value >= b.value; }
};
}
