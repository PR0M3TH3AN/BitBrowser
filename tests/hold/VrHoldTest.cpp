// SPDX-License-Identifier: MIT
#include "VrHold.h"
#include <cstdio>
#include <cstdlib>
static void is(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "failed: %s\n", what); std::exit(1); } }
int main() {
  crow::VrHold hold;
  is(!hold.holds(false), "no hold at first");
  is(hold.holds(true), "a crossing holds the visitor");
  hold.release();
  is(!hold.holds(true), "leaving ends it at once, though the engine still holds");
  is(!hold.holds(true), "and it stays ended while the engine is slow to let go");
  is(!hold.holds(false), "the engine lets go");
  is(hold.holds(true), "the next crossing holds again");
  hold.holds(false);
  hold.release();
  is(!hold.holds(false), "leaving a world, with no crossing");
  is(hold.holds(true), "doesn't spoil the next one");
  std::puts("VrHold tests passed");
}
