// SPDX-License-Identifier: MIT
// What each hand does beside a window on the arm is the window's or the world's, never both (wolvic 0270).
#include "ArmUp.h"
#include "HandShare.h"
#include "PanelRest.h"
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace crow;

static void is(bool ok, const char* what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  std::exit(1);
}

int main() {
  const uint64_t trigger = 1, grip = 2;
  {
    HandShare h;
    h.Begin(0, false);
    h.Frame(false, trigger, false);
    is(!h.Ours(), "pressed beside the window: the world's");
    h.Frame(true, trigger, false);
    is(!h.Ours(), "and it goes on as the ray crosses the window");
    h.Frame(true, 0, false);
    h.Frame(true, trigger, false);
    is(h.Ours() == trigger, "pressed on the window: the window's");
    h.Frame(false, trigger | grip, false);
    is(h.Ours() == trigger, "it stays so when the ray slips off; a new press there is the world's");
    h.Frame(false, 0, false);
    h.Frame(false, trigger, false);
    is(!h.Ours(), "let go once, the next is the world's");
  }
  {
    HandShare h;
    h.Begin(trigger, true);
    h.Frame(true, trigger, true);
    is(!h.Ours() && !h.StickOurs(), "held as the window came: the world's, and walking goes on across it");
    h.Frame(true, 0, false);
    h.Frame(true, 0, true);
    is(h.StickOurs(), "pushed on the window: it scrolls");
    h.Frame(false, 0, true);
    is(h.StickOurs(), "nobody starts to walk because the ray slipped off or the window went");
    h.Frame(false, 0, false);
    h.Frame(false, 0, true);
    is(!h.StickOurs(), "pushed anew: they walk");
  }
  {
    HandShare h;
    h.Carry(trigger, true);
    is(h.Ours() == trigger && !h.StickOurs(), "the carrying hand: no button is heard, its stick walks");
    h.Frame(false, trigger, true);
    is(h.Ours() == trigger, "the window went: that trigger never fires");
    h.Frame(false, 0, true);
    h.Frame(false, trigger, true);
    is(!h.Ours(), "pressed anew it does");
  }
  // Whatever the hands do: a press goes to one of the two, from its beginning to its end.
  std::mt19937 any(7);
  HandShare h;
  uint64_t was = 0, ours = 0;
  bool window = true;
  for (int i = 0; i < 200000; ++i) {
    uint64_t now = was;
    for (int b = 0; b < 7; ++b) if (any() % 9 == 0) now ^= (uint64_t) 1 << b;
    if (any() % 50 == 0) window = !window;
    const bool on = window && any() % 3 == 0;
    h.Frame(on, now, false);
    is((h.Ours() & ~now) == 0, "only what is held");
    is((h.Ours() & was & now) == (ours & now), "a press never changes sides");
    is((h.Ours() & now & ~was) == (on ? now & ~was : 0), "and belongs where it began");
    was = now;
    ours = h.Ours();
  }

  using Says = SqueezeBack::Says;
  {
    SqueezeBack s;
    is(s.Frame(5, 0, true) == Says::Nothing, "nothing is held back without a window");
    s.Start(5, 1.0);
    is(s.Frame(5, 1.0, true) == Says::Off, "not in the picture the hand has its place back in");
    is(s.Frame(6, 1.014, true) == Says::Off, "nor after one picture: that may have been on its way");
    is(s.Frame(7, 1.028, true) == Says::On, "then the world hears it");
    is(s.Frame(8, 1.042, true) == Says::On && s.Frame(9, 1.056, true) == Says::On, "and goes on hearing it");
    is(s.Frame(10, 1.07, true) == Says::Nothing && !s.Waits(), "from then on it is the hand's own");
  }
  {
    SqueezeBack s;
    s.Start(5, 1.0);
    is(s.Frame(5, 1.05, true) == Says::Off && s.Frame(5, 1.1, true) == Says::On, "a page that shows nothing: a tenth of a second");
  }
  {
    // Let go before the world was told: it is never told.
    SqueezeBack s;
    s.Start(5, 1.0);
    is(s.Frame(6, 1.014, false) == Says::Off && s.Frame(7, 1.028, false) == Says::Nothing && !s.Waits(), "let go: nothing is handed on");
    is(s.Frame(8, 1.042, true) == Says::Nothing, "the next squeeze is the hand's own");
  }
  {
    // Let go just after: a squeeze and its end, each long enough to be seen.
    SqueezeBack s;
    s.Start(5, 1.0);
    is(s.Frame(7, 1.014, true) == Says::Off, "one picture");
    is(s.Frame(8, 1.028, true) == Says::On && s.Frame(9, 1.042, false) == Says::On, "told, then let go: heard");
    is(s.Frame(10, 1.056, false) == Says::Nothing, "and ended");
  }

  // The other hand.
  using namespace arm;
  const Vec head{0, 1.6, 0}, facing{0, -0.5, -0.8660254};
  const Grip up{{-0.1, 1.35, -0.4}, {0, 1, 0}, {0, 0, 1}};
  const double dt = 1.0 / 72;
  {
    Raised r;
    for (int i = 0; i < 300; ++i) is(!r.Frame(dt, &up, head, facing, false, i % 60 < 5), "somebody shoots: nothing comes up");
    int n = 0;
    while (!r.Frame(dt, &up, head, facing, false, false)) is(++n < 72 * 2, "it comes in the end");
    const int since = 55 + n + 1;  // pictures: those of the loop, those it waited, and this one
    is(since > 72 * 1.3 && since < 72 * 1.3 + 3, "a second and a moment after the last shot");
    for (int i = 0; i < 100; ++i) is(r.Frame(dt, &up, head, facing, false, true), "one that is up stays as the other hand presses");
    r.Away();
    is(!r.Frame(dt, &up, head, facing, true, false), "the hand takes hold of something: gone");
    for (int i = 0; i < 200; ++i) is(!r.Frame(dt, &up, head, facing, true, false), "and stays away while it holds it");
  }
  {
    Raised r;
    r.Take();
    is(r.Frame(dt, &up, head, facing, false, true), "asked for from that arm's own menu: there at once, though a hand just pressed");
  }

  // Arm down for five seconds with a file list open: nothing changes, not for one picture.
  {
    PanelRest rest;
    int32_t front = 7;
    int changes = 0;
    rest.MustBeSeen(true, 7);
    for (int i = 0; i < 360; ++i) {
      if (rest.Rest(front, 7)) {
        ++changes;
        rest.Front(7);
        front = 7;
      }
    }
    is(changes == 0 && front == 7, "what has to be seen doesn't blink");
    rest.MustBeSeen(false, 7);
    is(rest.Rest(front, 7) && front == 0, "answered: now it goes");
    rest.Keep(9, 7);
    is(rest.Waiting(9) == 0 && rest.Waiting(0) == 7, "the app says it rests under a question");
    // The world is left, or another one entered, meanwhile.
    rest.Gone(7);
    is(rest.Resting() == 0 && rest.Waiting(0) == 0, "nothing stays behind");
  }
  std::puts("Share tests passed");
}
