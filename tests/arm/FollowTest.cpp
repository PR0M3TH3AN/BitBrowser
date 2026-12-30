// SPDX-License-Identifier: MIT
// Where a window opened from an arm's menu stands, picture after picture (wolvic 0271).
#include "ArmFollow.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <random>
using namespace crow::arm;

static void is(bool ok, const char* what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  std::exit(1);
}

const double dt = 1.0 / 72;
const Vec head{0, 1.6, 0}, facing{0, -0.5, -0.8660254};
const Grip up{{-0.1, 1.35, -0.4}, {0, 1, 0}, {0, 0, 1}};
const Grip down{{-0.25, 0.8, 0}, {1, 0, 0}, {0, 0, 1}};

struct Person {
  Follow follow;
  bool holds = false, other = false, answer = false;
  Stands one(const Grip* g) { return follow.Frame(dt, g, head, facing, holds, other, answer); }
  Stands after(const Grip* g, double seconds) {
    Stands s = one(g);
    for (int i = 1; i < seconds / dt; ++i) s = one(g);
    return s;
  }
};

int main() {
  {
    Person p;
    p.other = true;  // the press that asked for it
    p.follow.Open();
    is(p.one(&up) == Stands::Arm, "asked for on that arm: there in the first picture");
    is(p.after(&up, 2) == Stands::Arm, "and it stays");
    is(p.after(&down, 0.4) == Stands::Arm && p.after(&down, 0.3) == Stands::Away, "arm down: gone after half a second");
    p.other = false;
    is(p.after(&down, 60) == Stands::Away, "and stays away");
    is(p.after(&up, 0.2) == Stands::Away && p.after(&up, 1) == Stands::Arm, "raised: there again");
    p.follow.LetGo();
    p.holds = true;
    is(p.after(&up, 5) == Stands::Away, "the hand holds something: it stays away");
    p.holds = false;
    is(p.after(&up, 60) == Stands::Away, "let go of the button, the thing may still be in the hand: the arm was never down");
    is(p.after(nullptr, 0.3) == Stands::Away && p.after(&up, 5) == Stands::Away, "a moment out of sight isn't down");
    p.one(&down);
    is(p.after(&up, 1) == Stands::Arm, "down once, however briefly, and raised: there");
  }
  {
    Person p;
    p.follow.Open();
    is(p.one(&down) == Stands::Eyes && p.after(&down, 60) == Stands::Eyes, "asked for with the arm down: whoever asks sees it");
    is(p.after(&up, 1) == Stands::Arm, "from there onto the arm once it is raised");
  }
  {
    Person p;
    p.holds = true;
    p.follow.Open();
    is(p.one(&up) == Stands::Eyes, "asked for while that hand holds something: before the eyes");
    p.holds = false;
    is(p.after(&up, 10) == Stands::Eyes && p.after(&down, 3) == Stands::Eyes && p.after(&up, 3) == Stands::Eyes,
       "and it doesn't jump onto the arm by itself");
    p.follow.OnArm();
    is(p.one(&up) == Stands::Arm, "asked onto the arm: there");
  }
  {
    Person p;
    p.follow.Open();
    is(p.one(nullptr) == Stands::Eyes, "an arm that isn't tracked: before the eyes");
  }
  {
    Person p;
    p.follow.Open();
    is(p.one(&up) == Stands::Arm, "on the arm");
    p.follow.InFront();
    is(p.one(&up) == Stands::Eyes && p.after(&up, 60) == Stands::Eyes, "\"In front of me\": there at once, though the arm stays up");
    is(p.after(&down, 60) == Stands::Eyes && p.after(&up, 60) == Stands::Eyes, "and there it stays, whatever the arm does");
    p.answer = true;
    p.one(&up);
    p.answer = false;
    p.follow.Open();
    is(p.one(&up) == Stands::Eyes && p.after(&up, 5) == Stands::Eyes, "also after a file list was in front of it");
    p.follow.OnArm();
    is(p.after(&up, 1) == Stands::Arm, "\"On my arm\": there again");
    p.follow.InFront();
    p.one(&down);
    p.follow.OnArm();
    is(p.after(&down, 60) == Stands::Eyes, "pressed with the arm down: it isn't taken away from their eyes");
    is(p.after(&up, 1) == Stands::Arm, "and goes there once it is raised");
    p.follow.InFront();
    p.one(&up);
    p.follow.Anew();
    p.follow.Open();
    is(p.one(&up) == Stands::Arm, "opened anew from an arm's menu: on the arm");
  }
  {
    Person p;
    p.follow.Open();
    p.one(&up);
    p.answer = true;
    int changes = 0;
    Stands was = p.one(&up);
    is(was == Stands::Eyes, "something to answer: before the eyes, though the arm is up");
    for (int i = 0; i < 360; ++i) {
      const Stands s = p.one(i % 90 < 45 ? &up : &down);
      changes += s != was;
      was = s;
    }
    is(!changes, "whatever the arm does, until it is answered");
    p.answer = false;
    is(p.after(&down, 5) == Stands::Eyes, "answered with the arm down: it isn't taken away under their eyes");
    is(p.after(&up, 1) == Stands::Arm, "raised: on the arm again");
  }
  {
    Person p;
    p.follow.Open();
    p.one(&up);
    is(p.after(&down, 1) == Stands::Away, "down");
    p.follow.Refused();
    is(p.after(&down, 60) == Stands::Eyes, "the app wouldn't hide it: no coming and going");
  }

  // Which arm.
  const Side l = Side::Left, r = Side::Right;
  is(ArmFor(&l, true, true) == r && ArmFor(&r, true, true) == l, "the arm that didn't press");
  is(ArmFor(nullptr, false, true) == r && ArmFor(nullptr, true, false) == l, "not known: the raised one");
  is(ArmFor(nullptr, true, true) == l && ArmFor(nullptr, false, false) == l, "still not known: the left");

  const Vec foot{0, -0.4225, -1.5};
  const auto apply = [](const std::array<float, 16>& m, const Vec& v) {
    return Vec{m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12], m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13],
               m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14]};
  };
  {
    Stand s;
    is(!s.Frame(dt, nullptr, l, head, 0.359, foot, false), "no arm yet, no place");
    is(s.Frame(dt, &up, l, head, 0.359, foot, false), "a place");
    const Place p = PlaceOn(up, l, head, nullptr, 0.359);
    is(Length(apply(s.Matrix(), foot) - p.foot) < 1e-5, "its lower edge's middle is on the arm's place");
    const Vec a = apply(s.Matrix(), {-0.69, 0, -1.5}), b = apply(s.Matrix(), {0.69, 0, -1.5});
    is(std::abs(Length(b - a) - 1.38 * kScale) < 1e-5, "35.9 cm wide");
    is(Dot(p.face, head - p.foot) > 0, "its face to the eyes");
    const auto was = s.Matrix();
    Grip moved = up;
    moved.at.x += 0.03;
    is(s.Frame(dt, &moved, l, head, 0.359, foot, true) && s.Matrix() == was, "under a press it stands still");
    for (int i = 0; i < 90; ++i) s.Frame(dt, &moved, l, head, 0.359, foot, true);
    is(s.Matrix() != was, "a second at most");
    const auto now = s.Matrix();
    is(s.Frame(dt, nullptr, l, head, 0.359, foot, false) && s.Matrix() == now, "the arm is lost: it stays where it was");
  }
  // No place that isn't a number goes any further.
  const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
  std::mt19937 any(11);
  std::uniform_real_distribution<double> some(-1, 1);
  Stand s;
  bool has = false;
  int broken = 0;
  for (int i = 0; i < 200000; ++i) {
    if (any() % 200 == 0) {
      s.Anew();
      has = false;
    }
    const auto unit = [&] { return Unit({some(any), some(any), some(any)}, {0, 1, 0}); };
    Grip g{{some(any), 1 + some(any), some(any)}, unit(), unit()};
    Vec eyes{some(any), 1.6, some(any)};
    double* all[] = {&g.at.x, &g.at.y, &g.at.z, &g.palm.x, &g.palm.y, &g.palm.z, &g.z.x, &g.z.y, &g.z.z, &eyes.x, &eyes.y, &eyes.z};
    const int kind = any() % 6;
    if (kind == 0) *all[any() % 12] = any() % 2 ? nan : inf;
    if (kind == 1) g.palm = g.z;            // two ways that are one
    if (kind == 2) g.z = {0, 0, 0};         // a controller that says nothing yet
    if (kind == 3) eyes = g.at;
    if (kind == 0 || kind == 2) ++broken;
    const bool ok = s.Frame(dt, &g, any() % 2 ? l : r, eyes, 0.359, foot, any() % 3 == 0);
    is(ok || !has, "a place once found isn't lost to a broken one");
    has = ok;
    if (ok) for (float f: s.Matrix()) is(std::isfinite(f), "a place that isn't a number");
  }
  is(broken > 1000, "broken ones were tried");
  std::puts("Follow tests passed");
}
