// Stand-in for Chromium's own, for tests/steps only.
#pragma once
#include <cstdint>
namespace base {
struct TimeDelta { int64_t us = 0; int64_t InMicroseconds() const { return us; }
  bool is_zero() const { return us == 0; }
  bool operator<(TimeDelta o) const { return us < o.us; }
  TimeDelta operator-(TimeDelta o) const { return {us - o.us}; }
  TimeDelta operator+(TimeDelta o) const { return {us + o.us}; } };
inline TimeDelta Seconds(int64_t s) { return {s * 1000000}; }
inline TimeDelta Microseconds(int64_t us) { return {us}; }
struct TimeTicks {
  int64_t us = 0;
  static TimeTicks Now() { return {}; }
  TimeDelta operator-(TimeTicks o) const { return {us - o.us}; }
  bool is_null() const { return us == 0; }
  bool operator<(TimeTicks o) const { return us < o.us; }
  TimeTicks operator+(TimeDelta d) const { return {us + d.us}; }
};
}  // namespace base
