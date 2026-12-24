// Compile against the actual patched Wolvic header.
#include "StarFlight.h"
#include <cassert>
#include <cstdio>
using crow::StarFlight;

static bool near(double a, double b, double by) { return std::fabs(a - b) <= by; }

int main() {
  // A day in December 2026, a time a float couldn't hold.
  const double day = 1798131600.0;
  StarFlight a;
  assert(!a.flying());
  a.begin(1, 1.6f, 2, 3, -4, day, 100);
  assert(a.flying() && a.middle[1] == 1.6f);
  assert(near(a.front[0], .6, 1e-6) && near(a.front[1], -.8, 1e-6));
  // A turn by yaw() of straight ahead (0,0,-1) is the way it runs.
  assert(near(-std::sin(a.yaw()), a.front[0], 1e-6) && near(-std::cos(a.yaw()), a.front[1], 1e-6));
  assert(near(a.time(false), StarFlight::OfDay(day), 1e-3) && a.time(true) == 0);

  // Uneven rounds of the loop: the pattern moves evenly and stays with the day.
  double now = 100, before = a.time(false), least = 1, most = 0;
  for (int i = 1; i <= 720; ++i) {
    const double at = 100 + i / 72.0 + (i % 3 - 1) * .003;
    a.step(day + (at - 100), at);
    const double moved = a.time(false) - before;
    before = a.time(false);
    if (i > 72) { least = std::fmin(least, moved); most = std::fmax(most, moved); }
    now = at;
  }
  assert(near(a.time(false), StarFlight::OfDay(day + (now - 100)), .02));
  assert(least > .5 / 72 * .7 && most < .5 / 72 * 1.3);

  // A long standstill: it goes on where the day is, never backwards.
  a.step(day + (now - 100) + 3, now + 3);
  assert(near(a.time(false), StarFlight::OfDay(day + (now - 100) + 3), .06) && a.time(false) > before);

  // Another page that starts now is at the same place.
  StarFlight b;
  b.begin(0, 0, 0, 0, 0, day + (now - 100) + 3, 5);
  assert(near(b.time(false), a.time(false), .06));
  assert(b.front[0] == 0 && b.front[1] == -1); // looking straight down: some way, never none

  // Over the end of the round.
  const double end = std::ceil(day / 4096) * 4096;
  StarFlight c;
  c.begin(0, 0, 0, 0, -1, end - .01, 0);
  for (int i = 1; i <= 72; ++i) c.step(end - .01 + i / 72.0, i / 72.0);
  assert(c.time(false) >= 0 && near(c.time(false), .495, .02));
  a.end();
  assert(!a.flying());
  std::puts("Stars tests passed");
}
