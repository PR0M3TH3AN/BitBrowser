// SPDX-License-Identifier: MIT
// Overlapped frames: both halves' rules, played against each other in random orders with a
// stand-in for Android's picture queue, which hands pictures out in order, one a fetch.
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <string>
#include <vector>

#include "OverlapFrames.h"
#include "PositionAge.h"
#include "wvr_overlap.h"

static_assert(crow::OverlapFrames<int>::kKept == wolvic::WvrOverlap::kKept, "both halves keep the same number");

enum Fault { NONE, TAKEN_IS_FETCHED, NO_CANCEL, ONE_BEFORE, SKIP_CLEARS_ALL, OLD_POSITION, ASKED_AT_START, FAULTS };
static const char* kNames[] = {"none", "\"taken\" said before the picture is fetched", "a round that doesn't fetch",
                               "the position before, not by number", "a skipped frame clears the one behind it",
                               "an old position under a new number, while not drawing",
                               "the next position asked for as the page starts"};

struct Run {
  Fault fault;
  wolvic::WvrOverlap engine;
  crow::OverlapFrames<uint64_t> shell;  // the stand-in position is its own number
  std::deque<uint64_t> queue;           // each picture's own stamp
  uint64_t wish = engine.Wish();  // what the engine has asked for
  uint64_t published = 0, taken = 0, lastStarted = 0, before = 0, now = 0;
  bool inHand = false, render = true, pageBusy = false, drawing = false, sideBySide = false;
  int shown = 0, deepest = 0;
  std::string wrong;

  explicit Run(Fault aFault) : fault(aFault) {}

  void ask() {
    if (engine.MayAsk()) wish = engine.Wish();
  }

  // Plays one event if it can happen now. The shell is one thread: it answers and takes only
  // while it isn't holding a round.
  bool play(int aEvent) {
    switch (aEvent) {
      case 0:  // the shell answers a wish
        if (inHand || !shell.wanted(wish)) return false;
        // Told not to draw, the headset gives no position: the wish stays set until it does.
        if (!render && fault != OLD_POSITION) return false;
        // It would only lie there until the page is done, and hands would trail.
        if (pageBusy) wrong = "a position given before the page handed in the frame before";
        shell.answer(wish, render ? wish : now);
        before = now;
        now = shell.answered();
        return true;
      case 1: {  // the page starts
        if (pageBusy || !engine.CanStart(shell.answered())) return false;
        const uint64_t number = engine.Start();
        if (number <= lastStarted) wrong = "a number used twice";
        lastStarted = number;
        pageBusy = true;
        if (fault == ASKED_AT_START) wish = engine.Wish();
        sideBySide = sideBySide || drawing;
        return true;
      }
      case 2:
        if (!pageBusy) return false;
        engine.Submitted();
        ask();
        pageBusy = false;
        drawing = true;
        return true;
      case 3:  // the page draws nothing
        if (!pageBusy) return false;
        engine.Skipped();
        ask();
        if (fault == SKIP_CLEARS_ALL) engine.Fetched(published);
        pageBusy = false;
        return true;
      case 4:
        engine.Drawn();
        drawing = false;
        return true;
      case 5:  // the engine copies and publishes
        if (!engine.CanCopy()) return false;
        published = engine.Copied();
        ask();
        queue.push_back(published);
        if (static_cast<int>(queue.size()) > deepest) deepest = queue.size();
        if (queue.size() > 1) wrong = "two pictures in the queue";
        return true;
      case 6:  // the shell hears of a picture
        if (inHand || published == taken) return false;
        taken = published;
        inHand = true;
        if (fault == TAKEN_IS_FETCHED) engine.Fetched(taken);
        return true;
      case 7: {  // the shell fetches it, and shows it or not
        if (!inHand) return false;
        inHand = false;
        if (!render && fault == NO_CANCEL) {
          engine.Fetched(taken);
          return true;
        }
        if (queue.empty()) {
          wrong = "nothing to fetch";
          return true;
        }
        const uint64_t stamp = queue.front();
        queue.pop_front();
        const uint64_t* position = fault == ONE_BEFORE ? &before : shell.find(taken);
        if (!position) {
          wrong = "a position forgotten too early";
        } else if (*position != stamp) {
          wrong = "a picture shown with another's position";
        }
        engine.Fetched(taken);
        if (render) ++shown;
        return true;
      }
      case 8:  // the headset says not to draw for a while
        render = !render;
        return true;
    }
    return false;
  }

  // Whatever has happened, a page that goes on drawing gets a new picture shown.
  bool goesOn() {
    render = true;
    const int had = shown;
    for (int i = 0; i < 60 && shown == had; ++i) {
      for (int event : {7, 6, 5, 4, 2, 1, 0}) {
        play(event);
        if (!wrong.empty()) return false;
      }
    }
    return shown > had;
  }
};

static std::string playAll(Fault aFault, int aRuns, long* aShown, bool* aOverlapped) {
  std::mt19937 random(20261222);
  const std::vector<int> events = {0, 0, 1, 1, 2, 2, 2, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8};
  for (int i = 0; i < aRuns; ++i) {
    Run run(aFault);
    for (int step = 0; step < 1000; ++step) {
      run.play(events[random() % events.size()]);
      if (!run.wrong.empty()) return run.wrong;
    }
    if (!run.goesOn()) return run.wrong.empty() ? "it stops for good" : run.wrong;
    *aShown += run.shown;
    *aOverlapped = *aOverlapped || run.sideBySide;
  }
  return "";
}

int main() {
  int failed = 0;
  {
    // How far ahead: two refreshes at first, then what the last pictures took, whatever one does.
    const int64_t refresh = 13888889;
    crow::OverlapAhead ahead;
    bool ok = ahead.ahead(refresh) == 2 * refresh;
    for (int i = 0; i < 5; ++i) ahead.took(3 * refresh);
    ok = ok && ahead.ahead(refresh) == 3 * refresh;
    ahead.took(40 * refresh);
    ok = ok && ahead.ahead(refresh) == 3 * refresh;
    for (int i = 0; i < 5; ++i) ahead.took(40 * refresh);
    ok = ok && ahead.ahead(refresh) == 6 * refresh;
    for (int i = 0; i < 5; ++i) ahead.took(0);
    ok = ok && ahead.ahead(refresh) == refresh;
    // An engine that starts its numbers afresh is answered, and finds nothing of the old session.
    crow::OverlapFrames<int> kept;
    for (int i = 1; i <= 7; ++i) kept.answer(i, i);
    ok = ok && !kept.wanted(7) && !kept.wanted(0) && kept.wanted(1);
    kept.answer(1, 100);
    ok = ok && *kept.find(1) == 100 && !kept.find(5) && !kept.find(6);
    // The log's line: every ten seconds, and nothing from before a pause.
    crow::OverlapAge age;
    int said = 0;
    for (int i = 0; i <= 720; ++i) said += age.shown(1000 * refresh + i * refresh, i == 700 ? 90 : i % 3 + 1);
    ok = ok && said == 1 && age.middle == 2 && age.oldest == 90 && age.pictures == 721;
    for (int i = 0; i <= 700; ++i) said += age.shown(5000 * refresh + i * refresh, 5);
    ok = ok && said == 1;
    // The page's waits: only while the position is all that's missing, from the first time it is.
    wolvic::WvrOverlap engine;
    ok = ok && engine.LacksPosition(0) && !engine.LacksPosition(1);
    engine.Start();
    ok = ok && !engine.LacksPosition(1);  // it has a frame in hand
    engine.Submitted();
    ok = ok && engine.LacksPosition(1);
    engine.Drawn(), engine.Copied(), engine.Start(), engine.Submitted();
    ok = ok && !engine.LacksPosition(2);  // two frames are behind it: that's no wait for a position
    wolvic::WvrOverlapWaits waits;
    said = 0;
    for (int i = 0; i <= 500; ++i) {
      const int64_t now = 5000000 + i * 20000;
      if (i % 2 || i == 300) waits.Lacks(now - (i == 300 ? 9000 : 4000)), waits.Lacks(now - 1000);
      said += waits.Started(now);
    }
    ok = ok && said == 1 && waits.middle == 4000 && waits.longest == 9000 && waits.frames == 501;
    // A speed test's three figures: a few very late pictures take the average above the 95th.
    auto& position = crow::PositionAge::Get();
    int32_t middle = 0, high = 0, average = 0;
    position.Start();
    for (int i = 0; i < 19; ++i) position.Shown(1000000, 51000000, 51000000);
    ok = ok && !position.Stop(middle, high, average);  // too few
    position.Start();
    for (int i = 0; i < 100; ++i) position.Shown(1000000, i < 4 ? 601000000 : i % 2 ? 41000000 : 55000000, 51000000);
    ok = ok && position.Stop(middle, high, average) && middle == 5400 && high == 5400 && average == 6912;
    position.Start();
    for (int i = 0; i < 30; ++i) position.Shown(1000000, 5000000000, 1000000);  // another clock
    ok = ok && !position.Stop(middle, high, average);
    std::printf("%s how far ahead, how old, how long waited, and numbers that start afresh\n", ok ? "ok  " : "FAIL");
    if (!ok) failed = 1;
  }
  for (int fault = NONE; fault < FAULTS; ++fault) {
    long shown = 0;
    bool overlapped = false;
    const std::string wrong = playAll(static_cast<Fault>(fault), 10000, &shown, &overlapped);
    const bool ok = fault == NONE ? wrong.empty() && overlapped && shown > 0 : !wrong.empty();
    std::printf("%s fault: %s -> %s\n", ok ? "ok  " : "FAIL", kNames[fault], wrong.empty() ? "nothing wrong" : wrong.c_str());
    if (fault == NONE) std::printf("     10000 random orders, %ld pictures shown\n", shown);
    if (!ok) failed = 1;
  }
  return failed;
}
