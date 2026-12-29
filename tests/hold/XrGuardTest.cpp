// Calls to the headset that fail (XrGuard.h): one is skipped, a second of them closes the world, once.
#include "XrGuard.h"

#include <cstdio>
#include <cstdlib>

using crow::XrGuard;

static void check(const bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "XrGuard: %s\n", what);
    std::exit(1);
  }
}

static constexpr int64_t kRound = 13900000;  // 72 pictures a second

int main() {
  {
    XrGuard g;
    int64_t t = 1;
    for (int i = 0; i < 1000; ++i, t += kRound) {
      if (i % 2) g.failed(t);  // every other one: poor, but the world is there
      g.roundDone(t, true);
      check(!g.takeClose(), "a world that still shows pictures stays open");
    }
  }
  {
    XrGuard g;
    int64_t t = 1;
    const int64_t start = t;
    int closes = 0;
    int64_t closedAt = 0;
    for (int i = 0; i < 500; ++i, t += kRound) {
      g.failed(t);
      g.failed(t);  // both eyes: still one round
      g.roundDone(t, true);
      if (g.takeClose()) {
        ++closes;
        closedAt = t;
      }
    }
    check(closes == 1, "it is closed once");
    check(closedAt - start >= XrGuard::kLong && closedAt - start < XrGuard::kLong + 2 * kRound, "after a second");
    g.roundDone(t, false);
    for (int i = 0; i < 100; ++i, t += kRound) {
      g.failed(t);
      g.roundDone(t, true);
      if (g.takeClose()) ++closes;
    }
    check(closes == 2, "the next world is watched afresh");
  }
  {
    XrGuard g;
    int64_t t = 1;
    for (int i = 0; i < 500; ++i, t += kRound) {
      g.failed(t);
      g.roundDone(t, false);
      check(!g.takeClose(), "BitBrowser's own room is never closed");
    }
  }
  {
    // One call that hangs for three seconds and then fails is still one picture.
    XrGuard g;
    g.failed(1);
    g.roundDone(1, true);
    g.failed(3 * XrGuard::kLong);
    g.roundDone(3 * XrGuard::kLong, true);
    check(!g.takeClose(), "two failures aren't enough, however long they took");
  }
  {
    // The end of a round is the last call of all, after its count: it closes the world just the same.
    XrGuard g;
    int64_t t = 1;
    int closes = 0;
    for (int i = 0; i < 100; ++i, t += kRound) {
      g.roundDone(t, true);
      if (g.takeClose()) ++closes;
      g.failed(t);
    }
    check(closes == 1, "a world whose pictures never arrive is closed once");
  }
  {
    XrGuard g;
    check(g.failed(5), "the first failure is in the log");
    check(!g.failed(6), "the next one right after isn't");
    check(g.failed(5 + XrGuard::kLong), "a second later it is again");
  }
  std::puts("XrGuard: ok");
  return 0;
}
