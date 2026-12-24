#include "RoomLayout.h"
#include <cstdio>
#include <cstdlib>
using namespace crow::room;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAILED: %s\n", what); std::exit(1); } }
static bool near(float a, float b, float e = 0.01f) { return std::fabs(a - b) < e; }
static V3 toward(const V3& a, const V3& b) { const V3 d = b - a; return d * (1.0f / d.length()); }
int main() {
  const V3 head{1.0f, 1.2f, 2.0f};
  // The first layout: monitor sized, in front, side by side, each facing the wearer.
  Place p[3];
  for (int i = 0; i < 3; ++i) {
    p[i] = First(i, head, 0.3f, 4.0f);
    check(Sane(p[i]) && InReach(p[i], head), "first place is a sane one");
    check(near(p[i].scale * 4.0f, 0.66f), "first width");
    const V3 n = Turn(p[i], {0, 0, 1});
    check(near(n.dot(toward(p[i].at, head)), 1.0f), "it faces the wearer");
    const V3 back = TurnBack(p[i], Turn(p[i], {0.3f, -0.2f, 0.7f}));
    check(near(back.x, 0.3f) && near(back.y, -0.2f) && near(back.z, 0.7f), "turn and back");
  }
  check(near(p[0].at.x, head.x - std::sin(0.3f) * 1.2f) && near(p[0].at.y, 1.14f), "front is straight ahead");
  V3 l; float d;
  check(Meet(p[0], head, toward(head, p[1].at), l, d) && l.x < 0, "left is on the left");
  check(Meet(p[0], head, toward(head, p[2].at), l, d) && l.x > 0, "right is on the right");
  check((p[1].at - p[0].at).length() > 0.66f, "side by side, not on one another");
  // The ray meets the middle, and never from behind.
  check(Meet(p[0], head, toward(head, p[0].at), l, d) && l.length() < 0.01f && near(d, 1.2f, 0.02f), "ray to the middle");
  check(!Meet(p[0], head, toward(p[0].at, head), l, d), "ray away");
  check(!Meet(p[0], p[0].at + toward(head, p[0].at) * 1.0f, toward(p[0].at, head) , l, d), "from behind");
  // What is held.
  const float w = 4.0f, h = 2.0f;
  check(Touched({0, -1.0f - 1.06f, 0}, w, h, 1.06f) == Part::Bar, "bar");
  check(Touched({-2.06f, -1.06f, 0}, w, h, 1.06f) == Part::Left && Touched({2.1f, -1.1f, 0}, w, h, 1.06f) == Part::Right, "corners");
  check(Touched({0, 0, 0}, w, h, 1.06f) == Part::None && Touched({1.9f, -0.9f, 0}, w, h, 1.06f) == Part::None, "the page itself is never a handle");
  check(Touched({2.06f, 0.8f, 0}, w, h, 1.06f) == Part::None, "nor its side");
  // Taking the bar moves nothing, then it follows the ray and faces the wearer.
  auto point = [&](const Place& q, const V3& local) { return q.at + Turn(q, local * q.scale); };
  Place q = p[0];
  const V3 hand{1.2f, 0.9f, 1.8f};
  V3 dir = toward(hand, point(q, {0, -2.06f, 0}));
  check(Meet(q, hand, dir, l, d) && Touched(l, w, h, 1.06f) == Part::Bar, "the hand meets the bar");
  Hold hold; hold.take(0, 1, Part::Bar, q, l, d, hand);
  hold.move(q, hand, dir, head, w, 0, 0, false);
  check((q.at - p[0].at).length() < 0.02f, "taking it moves nothing");
  dir = toward(hand, hand + V3{1.0f, 0.1f, -0.4f});
  for (int i = 0; i < 80; ++i) hold.move(q, hand, dir, head, w, 0, 0, false);
  check((point(q, l) - (hand + dir * d)).length() < 0.03f, "the bar is where the ray points");
  check(near(Turn(q, {0, 0, 1}).dot(toward(q.at, head)), 1.0f), "and it faces the wearer");
  check(near(q.scale, p[0].scale, 1e-6f), "moving never sizes");
  // Pushing and pulling stay in reach, and come back at once.
  for (int i = 0; i < 2000; ++i) hold.move(q, hand, dir, head, w, 0.014f, 0, false);
  check((q.at - hand).length() < 4.6f && InReach(q, hand), "not out of reach");
  const float far = (q.at - hand).length();
  for (int i = 0; i < 20; ++i) hold.move(q, hand, dir, head, w, -0.014f, 0, false);
  check((q.at - hand).length() < far - 0.5f, "pulling answers at once");
  for (int i = 0; i < 2000; ++i) hold.move(q, hand, dir, head, w, -0.014f, 0, false);
  check((q.at - hand).length() > 0.2f, "nor into the hand");
  // The stick to the side sizes, and the bar stays where the ray points; forward and back size nothing.
  const float before = q.scale;
  for (int i = 0; i < 30; ++i) hold.move(q, hand, dir, head, w, 0.004f, 0.014f, false);
  check(q.scale > before * 1.3f, "to the right is larger");
  check((point(q, l) - (hand + dir * kNearest)).length() < 0.05f, "and the bar stays where the ray points");
  for (int i = 0; i < 2000; ++i) hold.move(q, hand, dir, head, w, 0, 0.014f, false);
  check(near(q.scale * w, 2.5f, 0.01f), "largest by the stick");
  for (int i = 0; i < 4000; ++i) hold.move(q, hand, dir, head, w, 0, -0.014f, false);
  check(near(q.scale * w, 0.3f, 0.01f), "smallest by the stick");
  const float least = q.scale;
  for (int i = 0; i < 20; ++i) hold.move(q, hand, dir, head, w, 0.014f, 0.004f, false);
  check(near(q.scale, least, 1e-6f), "forward sizes nothing");
  // A hand: reaching out pushes, pulling back pulls.
  Place r = p[0]; Hold reach; dir = toward(hand, r.at);
  check(Meet(r, hand, dir, l, d), "hand"); reach.take(0, 2, Part::Bar, r, l, d, hand);
  for (int i = 0; i < 60; ++i) reach.move(r, hand + dir * 0.2f, dir, head, w, 0, 0, true);
  check((r.at - hand).length() > d * 1.5f, "reaching out pushes");
  // A corner sizes about the middle, within limits.
  Place s = p[0]; Hold size;
  const V3 corner{2.06f, -1.06f, 0};
  dir = toward(hand, point(s, corner));
  check(Meet(s, hand, dir, l, d), "corner"); size.take(0, 1, Part::Right, s, l, d, hand);
  size.move(s, hand, dir, head, w, 0, 0, false);
  check(near(s.scale, p[0].scale, 0.001f), "taking it sizes nothing");
  dir = toward(hand, point(p[0], corner * 1.5f));
  size.move(s, hand, dir, head, w, 0, 0, false);
  check(near(s.scale, p[0].scale * 1.5f, 0.002f) && near((s.at - p[0].at).length(), 0), "half as large again");
  dir = toward(hand, point(p[0], corner * 9.0f));
  if (Meet(s, hand, dir, l, d)) { size.move(s, hand, dir, head, w, 0, 0, false); check(s.scale * w <= 2.51f, "largest"); }
  dir = toward(hand, point(p[0], corner * 0.01f));
  size.move(s, hand, dir, head, w, 0, 0, false); check(near(s.scale * w, 0.3f), "smallest");
  // What storage may hold.
  Place bad = p[0]; bad.at.x = NAN; check(!Sane(bad), "not a number");
  bad = p[0]; bad.scale = 0; check(!Sane(bad), "no size"); check(!Sane(Place{}), "never set");
  bad = p[0]; bad.at.x += 6; check(!InReach(bad, head), "another room");
  // All windows by the line under the dock (wolvic 0165).
  for (const float usual: {4.2f, 5.2f}) {
    Together t; t.setUsual(usual);
    check(t.dock() == 1.0f, "nor the dock");
    for (float more: {-3.0f, -1.0f, 0.0f, 2.0f, 3.8f}) for (float size: {0.2f, 0.5f, 1.0f, 1.5f, 2.8f}) {
      Together d; d.setUsual(usual); d.set(more, size);
      const float seen = d.dock() * d.size() * usual / d.away();
      check(seen > 0.999f && seen < 1.301f, "the dock can always be caught, and is never in the way");
    }
    check(t.apart() == 1.0f && t.turned(4, 3.72f) == 0 && t.lowered(0.6f) == 0, "nor is anything placed apart");
    check(t.usual() && t.away() == usual && t.size() == 1.0f, "nothing moved is the usual layout");
    const V3 same = t.at({1, 2, -3}); check(near((same - V3{1, 2, -3}).length(), 0), "and every point stays");
    check(!t.move(0, 0) && t.usual(), "a stick at rest does nothing");
    for (int i = 0; i < 2000; ++i) t.move(0.014f, 0.004f);
    check(near(t.away(), 8.0f) && near(t.size(), 1.0f), "farthest, and forward sizes nothing");
    for (int i = 0; i < 2000; ++i) t.move(0.004f, 0.014f);
    check(near(t.away(), 8.0f) && t.size() > 1.6f && t.size() <= 2.8f, "a cinema");
    const float cinema = t.size();
    for (int i = 0; i < 4000; ++i) {
      t.move(-0.014f, 0);
      // The menu, placed from the eyes, stays before them and before the windows, never larger.
      const float menu = kMenuStands * t.apart();
      check(t.away() >= 1.199f && menu >= 0.45f && menu < t.away() - 0.4f && t.apart() <= 1.0f, "nearest, and the menu before the eyes");
      check(t.lowered(0) == 0 && t.lowered(-0.2f) == 0, "at the eyes' height and above it stays");
      check(t.lowered(0.6f) >= 0 && t.lowered(0.6f) < 0.19f, "the keyboard goes down by 11 degrees at most");
      check(t.away() / t.size() >= usual - kInside - 0.001f, "the side windows stay ahead");
    }
    check(near(t.away(), 1.2f) && t.size() < 0.35f && t.size() >= 0.2f, "near enough to look at a letter, and smaller for it");
    Together back = t;
    for (int i = 0; i < 4000; ++i) back.move(0.014f, 0);
    check(near(back.size(), cinema), "back out in the same hold they are as large as before");
    // Side by side, each 4 m: how much larger one at the side looks than the front one.
    for (float push: {0.003f, -0.003f}) {
      Together c; c.setUsual(usual);
      check(c.density(4680.0f) == 4680.0f, "the usual curve stays to the bit");
      float last = 4680.0f / 1256.637f;
      c.move(push, 0);
      for (int i = 0; i < 2000; ++i) {
        const float seen = c.away() / c.size(), radius = c.density(4680.0f) / 1256.637f, turn = 4.03f / radius;
        check(std::fabs(radius - last) < 0.06f, "the curve never jumps"); last = radius;
        const float x = radius * std::sin(turn), z = seen - radius + radius * std::cos(turn);
        const float larger = seen / std::sqrt(x * x + z * z) - 1.0f;
        const float today = usual > 5.0f ? 0.135f : 0.105f;  // at 5.2 m it is 13% with the old curve
        check(larger < today && larger > -0.105f && z > 0.0f, "a side window looks as large as the front one, and stays ahead");
        // A keyboard goes to the side as its window does.
        const float was = std::atan2(3.7242f * std::sin(4.03f / 3.7242f), usual - 3.7242f + 3.7242f * std::cos(4.03f / 3.7242f));
        check(near(was + c.turned(4.03f, 3.7242f), std::atan2(x, z), 0.002f) && near(c.turned(-4.03f, 3.7242f), -c.turned(4.03f, 3.7242f), 1e-5f), "with its window");
        check(c.turned(0, 3.7242f) == 0, "in front it stays in front");
        if (seen > 7.9f) check(std::fabs(larger) < 0.04f, "far off by a few percent at most");
        check(c.density(0.0f) == 0.0f && c.density(8400.0f) == 8400.0f, "flat stays flat, a single curved window as it is");
        c.move(push, 0);
      }
    }
    t.settle(); const float kept = t.size();
    for (int i = 0; i < 4000; ++i) t.move(0.014f, 0);
    check(near(t.size(), kept), "let go, that size is kept");
    for (int i = 0; i < 4000; ++i) t.move(0, -0.014f);
    check(near(t.size(), 0.2f), "smallest");
    check(near(t.at({0, kEyes, -usual}).y, kEyes) && near(t.at({0, kEyes, -usual}).z, -t.away()), "the front window at its distance, at the eyes' height");
    // Kept, and given back at the next start; a change of the usual distance goes with it.
    Together next; next.setUsual(usual); next.set(t.more(), t.size());
    check(near(next.away(), t.away()) && near(next.size(), t.size()), "the next start");
    next.set(0, 1); check(next.usual(), "put back");
    next.set(-1, 1); next.setUsual(usual + 0.5f); check(near(next.away(), usual - 0.5f), "a hand's push still counts");
    for (const float wrong: {NAN, INFINITY, 0.0f, -1.0f, 50.0f}) { next.set(-1, wrong); check(next.usual(), "a damaged size"); }
    next.set(NAN, 1); check(next.usual(), "a damaged distance");
    next.set(0.01f, 1.01f); next.settle(); check(next.usual(), "all but the usual is the usual");
  }
  std::puts("Room tests passed");
}
