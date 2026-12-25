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

  // The other way round: held as a window opens, let go, pressed again. Only the last one counts.
  crow::FreshPress fresh;
  const auto edge = [&](uint32_t button) { return (fresh.Now() & ~fresh.Before() & button) != 0; };
  constexpr uint32_t b = 32, menu = 8;
  fresh.Open();
  for (int i = 0; i < 3; ++i) {
    fresh.Frame(b | trigger);
    is(!edge(b) && !edge(trigger) && fresh.Now() == 0, "held as it opened: no press on it");
  }
  fresh.Frame(b | trigger | menu);
  is(edge(menu) && fresh.Now() == menu, "another button is a press at once");
  fresh.Frame(trigger);
  is(fresh.Now() == 0 && fresh.Before() == menu, "let go: no press either");
  fresh.Frame(trigger | b);
  is(edge(b) && !edge(trigger), "pressed again: counts, and the one still held doesn't");
  fresh.Frame(trigger | b);
  is(!edge(b), "once");
  fresh.Open();
  fresh.Frame(trigger | b);
  is(fresh.Now() == 0 && fresh.Before() == 0, "a second window in the first one's place: the same again");
  fresh.Frame(0);
  fresh.Frame(b);
  is(edge(b), "and pressed again there");
  std::puts("HeldPress tests passed");
}
