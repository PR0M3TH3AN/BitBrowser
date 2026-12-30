// SPDX-License-Identifier: MIT
#include "VrTurn.h"
#include <cstdio>
#include <cstdlib>
static void is(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "failed: %s\n", what); std::exit(1); } }
int main() {
  crow::VrTurn turn;
  is(!turn.Entering(), "nothing at first");
  const auto in = turn.Begin(true);
  is(turn.Entering(), "a world begins: the app has yet to answer");
  is(turn.Answered(in) && !turn.Entering(), "it has: the world goes on");
  const auto out = turn.Begin(false);
  is(!turn.Entering(), "nothing is waited for on the way out");
  const auto next = turn.Begin(true);
  is(!turn.Answered(out) && turn.Entering(), "the last world's end, heard late, doesn't let the next one begin");
  is(turn.Answered(next) && !turn.Entering(), "its own answer does");
  // Left again before the app has answered, as when the headset puts it aside.
  const auto gone = turn.Begin(true), left = turn.Begin(false);
  is(!turn.Entering() && !turn.Answered(gone), "a world that is gone isn't begun by its late answer");
  is(turn.Answered(left), "and its end counts");
  std::puts("VrTurn tests passed");
}
