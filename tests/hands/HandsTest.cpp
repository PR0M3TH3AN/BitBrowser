// SPDX-License-Identifier: MIT
// Hands and controllers are asked for the head's moment, and what happens when there's no position
// for it. The filter that steadies a hand's aim must survive the same time coming twice.
#include <cmath>
#include <cstdio>
#include <vector>

#include "InputMoment.h"
#include "OneEuroFilter.h"

static int failed = 0;
static void check(bool aOk, const char* aWhat) {
  std::printf("%s %s\n", aOk ? "ok  " : "FAIL", aWhat);
  if (!aOk) failed = 1;
}

int main() {
  using crow::HandMoment;
  using crow::InputMoment;
  // The display changes from 72 to 90 Hz and back, and one frame is late. In a world the head is
  // asked for one refresh ahead, outside it isn't.
  const int64_t periods[] = {13888889, 13888889, 11111111, 11111111, 27777778, 13888889};
  bool same = true, once = true;
  int64_t frame = 1000000000;
  for (bool world : {true, false}) {
    for (int64_t period : periods) {
      frame += period;
      const InputMoment moment{world ? frame + period : frame, frame};
      std::vector<int64_t> asked;
      HandMoment hand;
      hand.begin(moment);
      hand.locate([&](int64_t aTime) { asked.push_back(aTime); return true; });
      same = same && asked.front() == moment.head;
      once = once && asked.size() == 1;
    }
  }
  check(same, "asked for the head's moment, also when the refresh changes");
  check(once, "asked once when there's a position");

  const InputMoment ahead{200, 100};
  std::vector<int64_t> asked;
  // One frame of one hand, which asks for three positions, as the shell does. Says where each was
  // placed: the head's moment, the frame's own, or 0 for nowhere.
  const auto play = [&](HandMoment& aHand, const InputMoment& aMoment, bool aLater, bool aFrame) {
    aHand.begin(aMoment);
    int64_t where = 0;
    for (int i = 0; i < 3; ++i) {
      int64_t last = 0;
      const bool had = aHand.locate([&](int64_t aTime) {
        asked.push_back(aTime);
        last = aTime;
        return aTime == aMoment.head ? aLater : aFrame;
      });
      const int64_t now = had ? last : 0;
      if (i > 0 && now != where) where = -1;  // one hand in two places
      else where = now;
    }
    return where;
  };
  {
    HandMoment hand;
    check(play(hand, ahead, true, true) == 200 && play(hand, ahead, false, true) == 100,
          "no position that far ahead: the frame's own time, as before");
    check(play(hand, ahead, false, false) == 0, "no position at all: said so, not made up");
    check(play(hand, ahead, true, false) == 200, "only the later moment has one: used, not hidden");
  }
  {
    // At the edge of tracking: there, gone, there, gone. It must move once, not every frame.
    HandMoment hand, other;
    int moves = 0;
    bool otherStays = true;
    int64_t had = play(hand, ahead, true, true);
    for (int i = 0; i < 200; ++i) {
      const int64_t now = play(hand, ahead, i % 2 == 1, true);
      moves += now != had;
      had = now;
      otherStays = otherStays && play(other, ahead, true, true) == 200;
    }
    check(moves == 1 && had == 100, "yes and no in turn: it falls back once and stays there");
    check(otherStays, "the other hand isn't touched by it");
    play(hand, ahead, false, true);  // the last "no"; the good frames are counted from here
    int frames = 0;
    while (play(hand, ahead, true, true) == 100 && frames < 100) ++frames;
    check(frames == HandMoment::kSteadyFrames, "back to the head's moment after 10 good frames in a row");
    play(hand, ahead, true, true);
    check(hand.fellBack == 201 + frames && other.fellBack == 0, "the frames that fell back are counted, by hand");
  }
  {
    // A hand out of sight altogether says nothing about how steady it is when it comes back.
    HandMoment hand;
    play(hand, ahead, true, true);
    for (int i = 0; i < 5; ++i) play(hand, ahead, false, false);
    check(play(hand, ahead, true, true) == 200, "a hand that comes back is at the head's moment at once");
  }
  {
    HandMoment hand;
    asked.clear();
    hand.begin({100, 100});
    check(!hand.locate([&](int64_t aTime) { asked.push_back(aTime); return false; }) && asked.size() == 1,
          "outside a world the same time isn't asked twice");
  }

  // Leaving a world: the time asked for stands still for one frame, or goes back a little.
  crow::OneEuroFilterVector filter;
  int64_t time = 1000000000;
  float place[3] = {0.f, 1.f, 0.f};
  float* out = nullptr;
  bool sound = true;
  for (int i = 0; i < 40; ++i) {
    place[0] = 0.01f * i;
    const int64_t step = i == 20 ? 0 : i == 30 ? -500 : 13888889;
    const float had = out ? out[0] : 0.f;
    out = filter.filter(time += step, place);
    for (int j = 0; j < 3; ++j) sound = sound && std::isfinite(out[j]);
    if (step <= 0) sound = sound && out[0] == had;
  }
  check(sound && std::fabs(out[0] - place[0]) < 0.1f, "the same time twice keeps the last good place, and it follows on");
  return failed;
}
