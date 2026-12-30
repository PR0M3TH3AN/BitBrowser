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

  // Leaving a world whose engine has stopped.
  crow::VrLeft left;
  is(!left.counts(false, 0) && left.counts(true, 1), "a world runs");
  left.leave(true, 10);
  is(left.counts(true, 10) && left.counts(true, 10.2), "left: the engine may say so itself, as always");
  left.leave(true, 10.2);
  is(!left.counts(true, 10.31), "it doesn't: the visitor is out, also after pressing twice");
  is(!left.counts(true, 60), "and the old session never brings them back");
  is(!left.counts(false, 61) && left.counts(true, 62) && left.counts(true, 99), "it ends at last: the next world counts");
  left.leave(true, 100);
  is(!left.counts(false, 100.02) && left.counts(true, 100.05) && left.counts(true, 101), "an engine that answers: the next one counts at once");
  left.leave(false, 200);
  is(left.counts(true, 201), "nothing to leave: nothing is held against the next");
  std::puts("VrHold tests passed");
}
