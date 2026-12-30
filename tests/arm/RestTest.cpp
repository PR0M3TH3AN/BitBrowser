// SPDX-License-Identifier: MIT
// A panel over a world out of sight without being closed (wolvic 0269).
#include "HeldPress.h"
#include "PanelRest.h"
#include <cstdio>
#include <cstdlib>
using namespace crow;

static void is(bool ok, const char* what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  std::exit(1);
}

int main() {
  const int32_t panel = 7, question = 9;
  int32_t front = panel;
  PanelRest rest;
  is(!rest.Rest(front, question) && front == panel, "only what stands in front rests");
  is(!rest.Rest(front, 0) && front == panel, "nobody asked");
  is(rest.Rest(front, panel) && front == 0, "out of sight: nothing is in front, for drawing and for the hands");
  is(rest.Resting() == panel && rest.Waiting(front) == panel, "and it isn't closed");
  is(!rest.Rest(front, panel) && rest.Resting() == panel, "twice is once");

  // The world asks something meanwhile: that stands in front, and the panel stays where it is.
  front = question; rest.Front(question);
  is(rest.Waiting(front) == 0, "nothing comes up over a question");
  front = 0;
  is(rest.Waiting(front) == panel, "answered: still out of sight, still there");
  front = panel; rest.Front(panel);
  is(rest.Resting() == 0 && rest.Waiting(0) == 0, "back in front");

  rest.Rest(front, panel);
  rest.Gone(question);
  is(rest.Resting() == panel, "another window closed");
  rest.Gone(panel);
  is(rest.Waiting(front) == 0, "closed out of sight: nothing brings it back");

  // The buttons in the picture it goes: held on the panel stays the panel's, all else is the world's.
  const uint64_t trigger = 1, grip = 2;
  HeldPress hand, other;
  hand.Panel(trigger);
  other.Panel(0);
  is(hand.World(trigger | grip) == trigger, "a press on the panel never ends in the world; the grip is the world's at once");
  is(other.World(trigger) == 0, "nor is anything kept from the other hand");
  is(hand.World(0) == 0 && hand.World(trigger) == 0, "let go and pressed again: the world's");

  // Something to answer ends with its window, and with the session, whether or not the app says so.
  PanelRest asks;
  front = panel;
  asks.MustBeSeen(true, panel);
  is(!asks.Rest(front, panel), "something to answer stays in sight");
  asks.Gone(question);
  is(asks.MustBeSeen(), "another window closed");
  asks.Gone(panel);
  is(!asks.MustBeSeen(), "its own window closed");
  asks.MustBeSeen(true, panel);
  asks.Ended();
  is(!asks.MustBeSeen() && asks.Rest(front, panel), "the session is over: the next one begins without it");

  // A window raised onto the arm in the moment it was closed.
  int32_t inFront = panel, worn = panel, by = 1, onArm = panel;
  PanelPlaces places{inFront, worn, by, onArm};
  places.Gone(question);
  is(inFront == panel && worn == panel && by == 1 && onArm == panel, "another window gone changes nothing");
  places.Gone(panel);
  is(!inFront && !worn && by == -1 && !onArm, "gone: no hand carries it, and nothing is in front");
  inFront = question; worn = 0; onArm = panel;
  places.Gone(panel);
  is(inFront == question && !onArm, "what stands in front instead stays there");
  std::puts("Rest tests passed");
}
