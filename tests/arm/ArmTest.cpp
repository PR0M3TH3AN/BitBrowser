// SPDX-License-Identifier: MIT
// Where a window goes on a forearm, and when an arm is up (wolvic 0268): the same as BitPortal's menu there.
#include "ArmUp.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace crow::arm;

struct Case {
  const char* name;
  bool left;
  Vec head;
  double bar;
  Vec at;
  double turn[4];
  bool back, thumb;
  double aside;
  Vec wrist, elbow, foot, right, up, face;
};
#include "cases.inc"

static void is(bool ok, const std::string& what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what.c_str());
  std::exit(1);
}
static bool same(const Vec& a, const Vec& b) { return Length(a - b) < 3e-6; }
static Vec turned(const double* q, const Vec& v) {
  const Vec u{q[0], q[1], q[2]};
  const Vec t = Cross(u, v) * 2;
  return v + t * q[3] + Cross(u, t);
}

int main() {
  // The kit's figures. One changed there and not here: the two would stand in different places.
  const double ours[] = {kScale, kJointUp, kJointBack, kJointThumb, kAlong, kEdge, kLift, kAround, kTip,
                         kAsideEnd, kAsideOut, kAsideOver, kTurnOver};
  static_assert(sizeof(ours) == sizeof(kMeasures));
  for (size_t i = 0; i < sizeof(ours) / sizeof(*ours); ++i) is(ours[i] == kMeasures[i], "figure " + std::to_string(i));

  // Those the cases don't carry: ARM_UP in arm-up.ts.
  const double times[] = {kShowAfter, kHideAfter, kHeldAfter}, theirs[] = {0.3, 0.5, 1};
  for (int i = 0; i < 3; ++i) is(times[i] == theirs[i], "time " + std::to_string(i));
  const auto limits = [](const Limits& a, const Limits& b) {
    return a.far == b.far && a.inView == b.inView && a.up == b.up && a.back == b.back && a.inside == b.inside;
  };
  is(limits(kComes, {0.7, 0.5, 0.6, 0.5, 0.75}) && limits(kStays, {0.8, 0.35, 0.35, 0.35, 0.35}), "limits");

  int cases = 0;
  for (const Case& c: kCases) {
    const Side side = c.left ? Side::Left : Side::Right;
    const Grip grip = GripFromWrist(c.at, turned(c.turn, {0, 1, 0}), turned(c.turn, {0, 0, 1}), side);
    const Place p = PlaceOn(grip, side, c.head, nullptr, c.bar);
    const std::string n = std::string(c.name) + ": ";
    is((p.seen == Face::Back) == c.back, n + "the face seen");
    is((p.edge == Edge::Thumb) == c.thumb, n + "the edge");
    is(p.aside == c.aside, n + "slid aside");
    is(same(p.wrist, c.wrist) && same(p.elbow, c.elbow), n + "the forearm");
    is(same(p.foot, c.foot), n + "the window's foot");
    is(same(p.right, c.right) && same(p.up, c.up) && same(p.face, c.face), n + "the window's ways");
    // The next picture with the arm as it was changes nothing.
    is(same(PlaceOn(grip, side, c.head, &p, c.bar + 1).foot, p.foot), n + "stays");
    ++cases;
  }
  is(cases == 12, "twelve cases");

  // An arm held just between two faces keeps the one it had; one turned well over changes, once.
  const auto rolled = [](double degrees) {
    const double a = degrees * M_PI / 180;
    return GripFromWrist({-0.1, 1.6, -0.4}, {std::cos(a), std::sin(a), 0}, {0, 0, 1}, Side::Left);
  };
  const Vec above{-0.1, 2.0, -0.4};
  for (double near: {-5.0, 0.0, 5.0}) for (Face had: {Face::Back, Face::Inside}) {
    Place was = PlaceOn(rolled(near), Side::Left, above, nullptr, 0);
    was.seen = had;
    is(PlaceOn(rolled(near), Side::Left, above, &was, 0).seen == had, "no flicker between two faces");
    is(PlaceOn(rolled(had == Face::Back ? -30 : 30), Side::Left, above, &was, 0).seen != had, "turned over");
  }

  // Up, down, and the moments between. The palm up, 45 cm before the eyes and a little below.
  const Vec head{0, 1.6, 0}, facing{0, -0.5, -0.8660254};
  const Grip up{{-0.1, 1.35, -0.4}, {0, 1, 0}, {0, 0, 1}};
  const Grip down{{-0.2, 0.9, -0.1}, {1, 0, 0}, {0, 0, 1}};
  const double dt = 1.0 / 72;
  const auto until = [&](Raised& r, const Grip* g, bool presses, bool want) {
    for (int i = 1; i <= 200; ++i) if (r.Frame(dt, g, head, facing, presses, false) == want) return i * dt;
    return -1.0;
  };
  const auto about = [&](double got, double want) { return got > want - 1e-9 && got < want + 2 * dt; };
  Raised r;
  is(about(until(r, &up, false, true), kShowAfter), "comes after 0.3 s");
  is(until(r, &up, true, false) < 0, "a press on the arm that carries it doesn't send it away");
  is(about(until(r, &down, false, false), kHideAfter), "goes after 0.5 s");
  // It pressed half a second ago: the rest of its busy second first.
  is(until(r, &up, false, true) > kShowAfter + 2 * dt, "still busy from the press");
  is(until(r, &down, false, false) > 0 && until(r, &down, false, true) < 0, "down for a while");
  is(about(until(r, &up, false, true), kShowAfter), "and comes again after 0.3 s");
  is(about(until(r, nullptr, false, false), kHideAfter), "lost from sight: as an arm that is down");
  is(until(r, &up, true, true) < 0, "a hand that presses doesn't bring it");
  is(about(until(r, &up, false, true), kHeldAfter + kShowAfter), "nor for a second afterwards");
  for (int i = 0; i < 20; ++i) is(r.Frame(dt, nullptr, head, facing, false, false), "a moment out of sight is nothing");
  is(r.Frame(dt, &up, head, facing, false, false) && until(r, &up, false, false) < 0, "and it is still there");
  // Turned until neither face is quite to the eyes: not enough to come, enough to stay.
  const Grip between{up.at, Unit({0.89, 0.45, 0}, {}), {0, 0, 1}};
  is(!IsUp(between, head, facing, false, false) && IsUp(between, head, facing, true, false), "held on to more loosely");
  is(!IsUp({head, {0, 1, 0}, {0, 0, 1}}, head, facing, false, false), "a hand at the eyes themselves");
  std::puts("Arm tests passed");
}
