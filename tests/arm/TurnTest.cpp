// The typing hand's wrist, as the world gets it (wolvic 0276): WristTurn.h against the kit's rule for a raised arm.
#include "HandShare.h"
#include "WristTurn.h"
#include <cstdio>
#include <cstdlib>
#include <functional>

using namespace crow::arm;

static void is(bool ok, const char* what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  std::exit(1);
}

const double dt = 1.0 / 72, deg = M_PI / 180;
const Vec head{0, 1.6, 0}, facing{0, -0.5, -0.8660254};

// A hand at a place whose ray goes to a window on the other arm, rolled about that ray.
struct Hand {
  Vec at{0.15, 1.3, -0.3}, ray = Unit(Vec{-0.1, 1.4, -0.45} - Vec{0.15, 1.3, -0.3}, {});
  double roll = 0;
  bool there = true;
  bool operator()(double turn, Grip& out) const {
    if (!there) return false;
    const Vec side = Unit(Cross(ray, {0, 1, 0}), {1, 0, 0});
    // The palm of a hand that points is square to its ray, z against it.
    out = {at, Turned(Turned(side, ray, roll), ray, turn), -ray};
    return true;
  }
};

int main() {
  // Turning: right-handed, about the ray itself nothing moves, and a place turned about its own point stays there.
  const Vec z{0, 0, 1};
  is(Length(Turned({1, 0, 0}, z, M_PI / 2) - Vec{0, 1, 0}) < 1e-12, "a quarter turn");
  const float place[16] = {1, 0, 0, 0, 0, 0, -1, 0, 0, 1, 0, 0, 3, 4, 5, 1};
  const auto own = TurnedAbout(place, {3, 4, 5}, z, 1.0);
  is(own[12] == 3 && own[13] == 4 && own[14] == 5 && own[15] == 1, "its place stays");
  const auto ray = TurnedAbout(place, {3, 4, 5}, {0, -1, 0}, 1.0);
  is(std::abs(ray[8]) < 1e-6 && std::abs(ray[9] - 1) < 1e-6 && std::abs(ray[10]) < 1e-6, "and what it is turned about");

  int asked = 0;
  for (int roll = -180; roll < 180; roll += 3) {
    Hand hand;
    hand.roll = roll * deg;
    Grip g;
    hand(0, g);
    const bool asks = IsUp(g, head, facing, false, false);
    asked += asks;
    WristTurn turn;
    is(turn.Frame(dt, false, false, head, facing, hand) == 0, "off the window: as it is");
    double before = 0;
    Raised kit;
    for (int i = 0; i < 144; ++i) {
      const double now = turn.Frame(dt, true, false, head, facing, hand);
      is(std::abs(now - before) < 65 * deg, "not in one jump");
      before = now;
      hand(now, g);
      is(!kit.Frame(dt, &g, head, facing, false, false), "the kit never sees a raised arm");
      if (i > 12) is(!IsUp(g, head, facing, false, false), "and after a moment none at all");
    }
    if (!asks && !Within(g, head, facing, WristTurn::kClear) && before == 0) continue;
    // By the least angle: half a degree less would still ask.
    hand(before - (before > 0 ? 0.5 : -0.5) * deg, g);
    is(Within(g, head, facing, WristTurn::kClear), "no farther than needed");
    turn.Frame(dt, false, false, head, facing, hand);
    is(std::abs(turn.Angle()) < std::abs(before), "off the window it begins to go back at once");
    for (int i = 0; i < 14; ++i) turn.Frame(dt, false, false, head, facing, hand);
    is(std::abs(turn.Angle()) < 0.01 * std::abs(before) + 0.002, "and is back within 0.2 s");
  }
  is(asked > 30, "the rule was asked at all");

  // Something of the world's in the hand: never, and at once.
  {
    Hand hand;
    for (int r = 0; r < 360; ++r) {
      Grip g;
      hand.roll = r * deg;
      if (hand(0, g) && IsUp(g, head, facing, false, false)) break;
    }
    WristTurn turn;
    for (int i = 0; i < 20; ++i) turn.Frame(dt, true, false, head, facing, hand);
    is(turn.Angle() != 0, "turned");
    is(turn.Frame(dt, true, true, head, facing, hand) == 0, "a shot: as the hand is, in that very picture");
    for (int i = 0; i < 20; ++i) is(turn.Frame(dt, true, true, head, facing, hand) == 0, "for as long as it lasts");
    hand.there = false;
    is(turn.Frame(dt, true, false, head, facing, hand) == 0, "nobody knows where the hand is");
  }

  // A hand that trembles by two degrees never makes what the world gets tremble by more than a little more.
  double worst = 0;
  for (int roll = -180; roll < 180; ++roll) {
    Hand hand;
    WristTurn turn;
    double low = 1e9, high = -1e9;
    for (int i = 0; i < 288; ++i) {
      hand.roll = (roll + 2 * std::sin(i * 0.9)) * deg;
      const double given = turn.Frame(dt, true, false, head, facing, hand) + hand.roll;
      if (i < 72) continue;
      low = std::min(low, given);
      high = std::max(high, given);
    }
    worst = std::max(worst, (high - low) / deg);
  }
  is(worst < 6, "no trembling at any edge");

  // At the edge of the view and of the reach.
  for (int edge = 0; edge < 2; ++edge) {
    Hand hand;
    for (int r = 0; r < 360; ++r) {
      Grip g;
      hand.roll = r * deg;
      if (hand(0, g) && g.palm.y > 0.7) break;
    }
    const Vec to = edge ? Unit({0.5, -0.3, -0.7}, {}) : Unit({std::sqrt(1 - 0.45 * 0.45), 0, 0}, {}) * std::sqrt(1 - 0.45 * 0.45) + facing * 0.45;
    WristTurn turn;
    int flips = 0;
    double was = 0, way = 0;
    for (int i = 0; i < 288; ++i) {
      const double shake = 0.004 * std::sin(i * 0.9);
      hand.at = head + to * (edge ? 0.75 + shake : 0.4) + (edge ? Vec{} : facing * shake);
      const double now = turn.Frame(dt, true, false, head, facing, hand);
      if (i > 72 && std::abs(now - was) > 0.5 * deg) {
        flips += way * (now - was) < 0;
        way = now - was;
      }
      was = now;
    }
    is(flips <= 1, edge ? "nor at arm's length" : "nor at the edge of the view");
  }

  // The kit's menu is on this arm already as the ray comes onto the window: turned until it goes, then less.
  {
    Hand hand;
    for (int r = 0; r < 360; ++r) {
      Grip g;
      hand.roll = r * deg;
      if (hand(0, g) && g.palm.y > 0.7) break;
    }
    WristTurn turn;
    Raised kit;
    Grip g;
    for (int i = 0; i < 72; ++i) {
      hand(turn.Frame(dt, false, false, head, facing, hand), g);
      kit.Frame(dt, &g, head, facing, false, false);
    }
    is(kit.Shown(), "it is up");
    double most = 0;
    int shown = 0;
    for (int i = 0; i < 144; ++i) {
      const double now = turn.Frame(dt, true, false, head, facing, hand);
      most = std::max(most, std::abs(now));
      hand(now, g);
      shown += kit.Frame(dt, &g, head, facing, false, false);
    }
    is(shown * dt < 0.8, "it goes, in little more than the kit's own half second");
    is(std::abs(turn.Angle()) < most - 5 * deg, "then no farther than needed");
  }

  // Whether the ray is on the window is what the share says.
  crow::HandShare share;
  share.Frame(true, 0, false);
  is(share.OnWindow(), "on it");
  share.Frame(false, 0, false);
  is(!share.OnWindow(), "off it");
  share.Frame(true, 0, false);
  share.Carry(0, false);
  is(!share.OnWindow(), "the hand that carries it isn't on it");
  std::printf("Turn tests passed (asked in %d of 120 rolls, tremble at most %.1f degrees)\n", asked, worst);
}
