// A world that gives no pictures while a window of ours is open (wolvic 0278): WorldHangs.h.
#include "WorldHangs.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using crow::WorldHangs;

static void is(bool ok, const char* what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  std::exit(1);
}

const double dt = 1.0 / 72;

struct World {
  WorldHangs hangs;
  double now = 100, next = 0;
  bool window = true, ought = true;
  int turns = 0;
  // every: seconds from picture to picture; 0: none.
  void run(double seconds, double every) {
    for (const double end = now + seconds; now < end; now += dt) {
      const bool picture = every > 0 && now >= next;
      if (picture) next = now + every;
      const bool was = hangs.Among();
      hangs.Round(now, ought, picture, window);
      turns += was != hangs.Among();
    }
  }
};

int main() {
  {
    World w;
    w.run(5, dt);
    w.run(0.9, 0);
    is(!w.hangs.Hangs(), "0.9 s: not yet");
    w.run(0.2, 0);
    is(w.hangs.Hangs() && w.hangs.Among(), "a second: our window among our stars");
    w.run(60, 0);
    w.run(dt, dt);
    is(w.hangs.Among(), "one picture isn't a world");
    w.run(0.1, dt);
    is(!w.hangs.Among() && !w.hangs.Hangs(), "steady ones: the world is back");
    is(w.turns == 2, "there and back, once");
  }
  for (double every: {0.26, 0.5, 1.0, 1.5, 2.0}) {
    World w;
    w.run(3, 0);
    w.turns = 0;
    w.run(60, every);
    is(w.turns == 0 && w.hangs.Among(), "a picture now and then: no switching to and fro");
  }
  {
    World w;
    w.run(3, 0);
    w.run(5, 0.1);
    is(!w.hangs.Among() && w.turns == 2, "ten a second are steady");
  }
  {
    World w;
    w.window = false;
    w.run(5, 0);
    is(w.hangs.Hangs() && !w.hangs.Among(), "no window of ours: the last picture stays, as ever");
    w.window = true;
    w.run(dt, 0);
    is(w.hangs.Among(), "opened then: seen at once");
    w.window = false;
    w.run(5, 0);
    is(w.hangs.Among(), "put away: still the stars, not a picture with the window in it");
  }
  {
    World w;
    w.run(0.5, dt);
    w.now += 600;
    w.run(0.5, 0);
    is(!w.hangs.Hangs(), "the headset was off: nobody had asked");
    w.run(0.6, 0);
    is(w.hangs.Hangs(), "but from then on it counts");
    w.ought = false;
    w.run(dt, 0);
    is(!w.hangs.Hangs() && !w.hangs.Among(), "left, or on the way to another world");
    w.ought = true;
    w.run(0.9, 0);
    is(!w.hangs.Hangs(), "the next one has its own second");
  }
  std::puts("Hangs tests passed");
}
