// SPDX-License-Identifier: MIT
// How long a head position lies unused before the page starts with it, how long the page waits for
// one, and how old it is when its picture is shown. Both halves' real rules on a clock; the costs
// are round guesses, so compare the ways with each other, not with a headset.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

#include "OverlapFrames.h"
#include "wvr_overlap.h"

static constexpr double kRefresh = 1000.0 / 72;
static constexpr double kStep = 0.02;

enum class Ask { AtStart, AtSubmit };
struct Seen {
  double lay, layWorst, waited, frame, shown, shownWorst;
};

static double Middle(std::vector<double>& aV) {
  std::sort(aV.begin(), aV.end());
  return aV.empty() ? 0 : aV[aV.size() / 2];
}

static Seen Play(double aPage, double aDraw, Ask aAsk, bool aMidRound) {
  std::mt19937 random(7);
  auto about = [&](double a) { return a * (0.9 + 0.2 * (random() % 1000) / 1000); };
  wolvic::WvrOverlap engine;
  crow::OverlapFrames<double> kept;  // when the position was given
  crow::OverlapAhead ahead;
  uint64_t wish = engine.Wish(), offered = 0, taken = 0;
  double pageEnds = -1, free = 0, start = 0, ready = 0;
  double roundAt = 0;                                  // the round's display time
  std::vector<double> draws;                           // when each frame handed in is drawn
  double graphicsFree = 0;
  enum { Waiting, InWait, Working } shell = Waiting;
  double shellUntil = 0, tick = 0;
  bool picture = false;
  std::vector<double> lay, waited, frame, shown;
  auto answer = [&](double now) {
    kept.answer(wish, now);
    ready = now;
  };
  auto ask = [&] {
    if (aAsk == Ask::AtSubmit && engine.MayAsk()) wish = engine.Wish();
  };
  for (double now = 0; now < 30000; now += kStep) {
    // The engine and its page.
    if (pageEnds >= 0 && now >= pageEnds) {
      pageEnds = -1;
      engine.Submitted();
      ask();
      graphicsFree = std::max(graphicsFree, now) + about(aDraw);
      draws.push_back(graphicsFree);
      free = now;
    }
    if (!draws.empty() && now >= draws.front() && engine.waiting()) engine.Drawn();
    if (engine.CanCopy()) {
      draws.erase(draws.begin());
      offered = engine.Copied();
      ask();
    }
    if (pageEnds < 0 && engine.CanStart(kept.answered())) {
      if (now > 3000) {
        lay.push_back(now - ready);
        waited.push_back(now - free);
        frame.push_back(now - start);
      }
      start = now;
      engine.Start();
      if (aAsk == Ask::AtStart) wish = engine.Wish();
      pageEnds = now + about(aPage);
    }
    // The shell's one thread, as TickOverlapped goes.
    if (now < shellUntil) continue;
    if (shell == Working) shell = Waiting;
    if (shell == InWait) {  // xrWaitFrame has come back
      roundAt = now + 2 * kRefresh;
      if (picture) {
        engine.Fetched(taken);
        const double given = *kept.find(taken);
        if (now > 3000) shown.push_back(roundAt - given);
      }
      if (aMidRound && kept.wanted(wish)) answer(now);
      shell = Working;  // the copy, the badge, xrEndFrame
      shellUntil = now + 2;
      continue;
    }
    picture = offered != taken;
    if (!picture && kept.wanted(wish)) {
      answer(now);
      shellUntil = now + 0.2;
      continue;
    }
    if (picture) {
      taken = offered;
      tick = std::max(tick + 1, std::ceil(now / kRefresh));
      shellUntil = tick * kRefresh;
      shell = InWait;
    }
  }
  Seen s;
  s.lay = Middle(lay), s.layWorst = lay.back();
  s.shown = Middle(shown), s.shownWorst = shown.back();
  double sum = 0;
  for (double f : frame) sum += f;
  s.frame = sum / frame.size();
  sum = 0;
  for (double w : waited) sum += w;
  s.waited = sum / waited.size();
  return s;
}

// Today's way: the page's work, its drawing and the headset's wait follow each other. The page gets
// its position once the headset has taken its last picture.
static Seen Today(double aPage, double aDraw) {
  std::mt19937 random(7);
  auto about = [&](double a) { return a * (0.9 + 0.2 * (random() % 1000) / 1000); };
  std::vector<double> frame, shown;
  double given = 0, tick = 0;
  while (given < 30000) {
    const double drawn = given + about(aPage) + about(aDraw);
    // The shell is free again 2 ms into its round: the copy, the badge, xrEndFrame.
    tick = std::max(tick + 1, std::ceil(std::max(drawn, given + 2) / kRefresh));
    const double now = tick * kRefresh;
    if (now > 3000) {
      shown.push_back(now + 2 * kRefresh - given);
      frame.push_back(now - given);
    }
    given = now;
  }
  Seen s{};
  s.shown = Middle(shown), s.shownWorst = shown.back();
  for (double f : frame) s.frame += f / frame.size();
  return s;
}

int main(int argc, char** argv) {
  const bool all = argc > 1 && !std::strcmp(argv[1], "all");
  int failed = 0;
  const double sides[][2] = {{4, 8}, {8, 8}, {12, 12}, {12, 25}, {25, 12}, {18, 18}, {25, 25}};
  if (all) std::printf("page draw  way                            lay mid/worst  page waits  frame   shown mid/worst (ms)\n");
  for (const auto& side : sides) {
    struct { const char* name; Ask ask; bool mid; } ways[] = {
        {"asked at start", Ask::AtStart, false},
        {"asked at start, mid-round too", Ask::AtStart, true},
        {"asked at submit", Ask::AtSubmit, false},
        {"asked at submit, mid-round too", Ask::AtSubmit, true}};
    if (all) {
      const Seen s = Today(side[0], side[1]);
      std::printf("%4.0f %4.0f  %-30s %5s  %5s   %7s  %7.1f   %5.1f /%5.1f\n", side[0], side[1], "today", "", "", "", s.frame,
                  s.shown, s.shownWorst);
    }
    double atStart = 0, noMid = 0;
    for (const auto& way : ways) {
      const Seen s = Play(side[0], side[1], way.ask, way.mid);
      if (all) std::printf("%4.0f %4.0f  %-30s %5.1f /%5.1f   %7.1f  %7.1f   %5.1f /%5.1f\n", side[0], side[1], way.name,
                           s.lay, s.layWorst, s.waited, s.frame, s.shown, s.shownWorst);
      if (&way == &ways[0]) atStart = s.lay;
      if (&way == &ways[2]) noMid = s.frame;
      if (&way == &ways[3] && (s.lay > kRefresh / 2 || s.frame > noMid + 0.1)) failed = 1;
    }
    // The clock can tell: asked for as the page starts, it lies there for as long as the page works.
    if (atStart < std::min(side[0], kRefresh) * 0.7) failed = 1;
  }
  std::printf("%s a position isn't left lying, and answering mid-round costs no frame time\n", failed ? "FAIL" : "ok  ");
  return failed;
}
