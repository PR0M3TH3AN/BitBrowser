// SPDX-License-Identifier: MIT
#include "HeldPress.h"
#include <cstdio>
#include <cstdlib>
static void is(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "failed: %s\n", what); std::exit(1); } }
int main() {
  constexpr uint64_t trigger = 1, grip = 2;
  crow::HeldPress held;
  is(held.World(trigger) == 0, "with no panel a press is the world's");
  held.Panel(trigger);
  is(held.World(trigger) == trigger, "held as the panel closes: not the world's");
  is(held.World(trigger | grip) == trigger, "another button pressed since is the world's");
  is(held.World(grip) == 0, "let go");
  is(held.World(trigger | grip) == 0, "the next press is the world's");
  held.Panel(trigger);
  held.Panel(0);
  is(held.World(0) == 0, "let go before the panel closed");
  is(held.World(trigger) == 0, "nothing stays behind");
  std::puts("HeldPress tests passed");
}
