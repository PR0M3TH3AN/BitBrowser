// SPDX-License-Identifier: MIT
#include "BoxWatch.h"
#include "PanelWatch.h"
#include "Surround.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
static void is(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "failed: %s\n", what); std::exit(1); } }
static bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
int main() {
  using crow::BoxWatch;
  using crow::Surround;
  const int64_t ms = 1000000;
  BoxWatch box;
  box.Round(5 * ms, false);
  box.World(5 * ms, false);
  box.Start(1000 * ms);
  for (int64_t t = 1014; t < 1500; t += 14) box.Round(t * ms, true);
  is(box.Stop(1500 * ms) == BoxWatch::Counts{0, 14, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0}, "a flat room, all well, nothing left from before");

  box.Start(0);
  int64_t now = 0;
  const auto round = [&](int64_t took, bool picture) { now += took * ms; box.World(now, picture); box.Round(now, true); };
  for (int i = 0; i < 20; ++i) round(14, true);
  for (int i = 0; i < 4; ++i) round(250, false);
  round(14, true);
  for (int i = 0; i < 20; ++i) round(28, true);
  box.Round(now += 14 * ms, false);
  round(300, false);
  is(box.Stop(now) == BoxWatch::Counts{5, 300, 1, 2, 1014, 1014 + 314, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20 * 14 + 250}, "a world held for a second, a black round, and one still held at the end");
  box.Round(now + 9000 * ms, false);
  box.Start(now);
  is(box.Stop(now) == BoxWatch::Counts{0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0}, "closed, nothing counts, and each box starts from nothing");

  box.Start(0);
  box.Round(14 * ms, true, {-39, 0, true, true});
  box.Round(28 * ms, true, {-8, 0, true, true});
  box.Round(42 * ms, true, {0, 2, true, true});
  box.Round(56 * ms, true);
  is(box.Stop(56 * ms) == BoxWatch::Counts{0, 14, 0, -1, 0, 0, 2, -8, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 14}, "two rounds refused, the last reason kept, and one without a window");
  box.Order(true);
  box.Start(0);
  for (bool wrong: {false, true, true, false, true}) box.Order(wrong);
  box.Round(14 * ms, true, {0, 0, false, true});
  box.Round(28 * ms, true, {0, 0, false, false});
  box.Round(42 * ms, false, {0, 0, false, false});
  box.Round(56 * ms, true);
  box.Round(70 * ms, true, {0, 0, true, false});
  is(box.Stop(70 * ms) == BoxWatch::Counts{0, 14, 1, -1, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 1}, "what went missing and what came in front counts as it begins, and not in a round with nothing shown");
  using crow::LayerNumbersFit;
  const float none = std::nanf(""), endless = INFINITY;
  is(LayerNumbersFit({0, -1, 2}, {0.5f, 0.1f}, 36, 36), "a window as it should be");
  is(!LayerNumbersFit({0, none, 2}, {0.5f}, 36, 36) && !LayerNumbersFit({endless}, {0.5f}, 36, 36), "a place that is none");
  is(!LayerNumbersFit({0}, {none}, 36, 36) && !LayerNumbersFit({0}, {0.0f}, 36, 36) && !LayerNumbersFit({0}, {-1.0f}, 36, 36), "a size that is none");
  is(!LayerNumbersFit({0}, {0.5f}, 0, 36), "no picture");

  // A window of ours over a world: what went wrong, and whose ray was on it as it began.
  using crow::PanelWatch;
  using Seen = PanelWatch::Seen;
  PanelWatch panel;
  panel.Round(5 * ms, Seen::Held, PanelWatch::kRight, 7);
  is(!panel.On(), "not open, nothing counts");
  now = 0;
  const auto shown = [&](int64_t took, Seen seen, int32_t hands) { now += took * ms; panel.Round(now, seen, hands, hands == PanelWatch::kRight ? 7 : hands ? 8 : 0); };
  panel.Start(0);
  for (int i = 0; i < 100; ++i) shown(33, Seen::Picture, 0);
  is(panel.On() && panel.Stop(now) == PanelWatch::Counts{3300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, "thirty pictures a second, all well");
  now = 0;
  panel.Start(0);
  shown(33, Seen::Picture, PanelWatch::kRight);
  shown(250, Seen::Held, PanelWatch::kRight);
  shown(250, Seen::Held, 0);
  shown(100, Seen::Picture, 0);
  shown(14, Seen::Held, 0);
  shown(14, Seen::Picture, PanelWatch::kLeft);
  shown(14, Seen::Loading, PanelWatch::kLeft);
  shown(14, Seen::Loading, 0);
  shown(14, Seen::Nothing, 0);
  shown(14, Seen::Picture, 0);
  shown(300, Seen::Picture, 0);
  shown(260, Seen::Held, 0);
  is(panel.Stop(now) == PanelWatch::Counts{1277, 528, 3, 600, 1160, 1, 14, 1, 0, 1, 1, 8},
     "held while the right ray was on it, one short wait that is none, the loading view under the left ray, nothing asked for once");

  // The headset off for 40 s, with a window open over a world.
  now = 0;
  panel.Start(0);
  shown(33, Seen::Picture, PanelWatch::kRight);
  panel.Pause();
  shown(40000, Seen::Picture, PanelWatch::kRight);
  shown(33, Seen::Picture, 0);
  is(panel.Stop(now) == PanelWatch::Counts{66, 33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, "a pause is no held world, not open and not pointed at");
  now = 0;
  panel.Start(0);
  shown(33, Seen::Picture, PanelWatch::kRight);
  shown(300, Seen::Picture, PanelWatch::kRight);
  panel.Pause();
  now += 40000 * ms;
  is(panel.Stop(now) == PanelWatch::Counts{333, 300, 1, 300, 300, 0, 0, 0, 0, 0, 1, 7}, "a true wait before a pause still counts, and one closed in the pause ends there");
  now = 0;
  panel.Start(0);
  shown(33, Seen::Picture, 0);
  shown(250, Seen::Held, 0);
  shown(50, Seen::Held, 0);
  panel.Pause();
  panel.Pause();
  shown(40000, Seen::Held, 0);
  shown(300, Seen::Picture, 0);
  is(panel.Stop(now) == PanelWatch::Counts{633, 0, 2, 300, 600, 0, 0, 0, 0, 0, 0, 0}, "held into a pause and held out of it, without the pause");

  box.Start(0);
  box.World(14 * ms, true);
  box.Pause();
  box.World(40014 * ms, true);
  box.World(40314 * ms, true);
  is(box.Stop(40314 * ms) == BoxWatch::Counts{0, 0, 0, 1, 300, 300, 0, 0, 0, 0, 0, 0}, "nor in a box");

  // More layers than the headset draws: how often that began, the most, and what it draws.
  box.Start(0);
  box.Round(14 * ms, true, {0, 0, true, true, 15, 16});
  box.Round(28 * ms, true, {0, 0, true, true, 17, 16});
  box.Round(42 * ms, true, {0, 0, true, true, 18, 16});
  box.Round(56 * ms, true, {0, 0, true, true, 16, 16});
  box.Round(70 * ms, true, {0, 0, true, true, 17, 16});
  is(box.Stop(70 * ms) == BoxWatch::Counts{0, 14, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 18, 16}, "no room for a bar, twice");

  // What was reported on 29 December: a hand points past the box, and the view goes black.
  box.Start(0);
  const auto said = [&](int64_t at, int32_t windows, bool hides, bool away) {
    crow::RoundSaid one;
    one.windows = windows; one.hides = hides; one.away = away;
    box.Round(at * ms, true, one);
  };
  for (int64_t t = 14; t <= 1400; t += 14) said(t, 6, false, false);
  said(1414, 5, false, false);  // One closes by itself: counted, and not laid to the ray.
  for (int64_t t = 1428; t <= 2800; t += 14) said(t, 5, false, false);
  said(2814, 5, true, false);   // It comes a round before the ray's crossing is said here.
  box.Past(2842 * ms);
  for (int64_t t = 2828; t <= 2898; t += 14) said(t, 5, true, false);
  said(2912, 3, false, false);
  for (int64_t t = 2926; t <= 4200; t += 14) said(t, 5, false, false);
  said(4214, 5, false, true);
  said(4228, 5, false, true);
  is(box.Stop(4228 * ms) == BoxWatch::Counts{0, 14, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 1,
      1 << BoxWatch::kFewer | 1 << BoxWatch::kHides, 1414}, "what came with the ray going past, and what came by itself");
  box.Start(0);
  for (int64_t t = 14; t <= 1400; t += 14) box.Round(t * ms, true);
  box.Past(1400 * ms);
  is(box.Stop(1400 * ms)[18] == 0, "pointing past with all well leaves nothing");
  box.Start(0);
  crow::RoundSaid unseen;
  unseen.blind = true;
  box.Round(14 * ms, true, unseen);
  box.Round(28 * ms, true, unseen);
  const auto blind = box.Stop(28 * ms);
  is(blind[20] == 1 && blind[16] == 0 && blind[18] == 0 && blind[19] == 0, "an eye that couldn't be looked at is said, and is no fault");

  // The wider view and the wider drawing have to agree: the picture's own edge stays where it is.
  float left = -0.94f, right = 0.70f;
  const float tl = std::tan(left), tr = std::tan(right);
  Surround::Widen(left, right);
  float from = 0.5f, to = 1.0f;
  Surround::Spread(from, to);
  const float atEdge = (0.5f - from) / (to - from), atRight = (1.0f - from) / (to - from);
  is(near(std::tan(left) + atEdge * (std::tan(right) - std::tan(left)), tl), "the left edge");
  is(near(std::tan(left) + atRight * (std::tan(right) - std::tan(left)), tr), "the right edge");
  is(left > -1.5707f && right < 1.5707f && left < -1.3f && right > 1.3f, "nearly half a turn, and never one");
  is(Surround::Calm(1.0f) == 0.0f && Surround::Calm(Surround::kFade) == 0.0f, "beside the picture its own edge");
  is(Surround::Calm(Surround::kCalm) == 1.0f && Surround::kCalm < Surround::kSpread, "one colour before the copy ends");
  is(Surround::Calm(3.0f) < Surround::Calm(4.0f), "more of it farther out");
  is(Surround::kPatch < Surround::kStrip && (Surround::kStrip - Surround::kPatch) % 2 == 0, "the shown part is inside its rows");
  std::puts("Box tests passed");
}
