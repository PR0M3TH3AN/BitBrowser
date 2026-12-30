// The order the windows are drawn in (wolvic 0260): a real order, whatever the windows' places are.
#include "DrawOrder.h"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include <random>
#include <vector>

using crow::DrawOrder;

namespace {

struct Item {
  int window;         // index into the windows
  bool pointer;
};
struct Window {
  int parent;         // index, -1 for none
  bool visible;
  int priority;
  float depth;
};
using Windows = std::vector<Window>;

bool belongsTo(const Windows& w, int child, int parent) {
  for (int i = w[child].parent; i >= 0; i = w[i].parent) if (i == parent) return true;
  return false;
}

// The rule before 0260, as it stood in BrowserWorld.cpp.
bool before(const Windows& w, const Item& a, const Item& b) {
  const Window& wa = w[a.window];
  const Window& wb = w[b.window];
  if (wa.visible && wb.visible) {
    if (belongsTo(w, a.window, b.window)) return true;
    if (belongsTo(w, b.window, a.window)) return false;
    if (wa.priority != wb.priority) return wa.priority > wb.priority;
  }
  const float da = wa.visible ? wa.depth - (a.pointer ? 0.02f : 0.0f) : 1.0f;
  const float db = wb.visible ? wb.depth - (b.pointer ? 0.02f : 0.0f) : 1.0f;
  return da < db;
}

DrawOrder place(const Windows& w, const Item& a) {
  const Window& own = w[a.window];
  DrawOrder result;
  if (own.visible) {
    result = DrawOrder::Of(own.priority, own.depth, a.window);
    for (int i = own.parent; i >= 0; i = w[i].parent) {
      result = result.InFrontOf(w[i].visible, w[i].priority, w[i].depth);
    }
  }
  return result.With(a.pointer ? DrawOrder::Pointer : DrawOrder::Window, a.window);
}
bool now(const Windows& w, const Item& a, const Item& b) { return place(w, a) < place(w, b); }

using Rule = bool (*)(const Windows&, const Item&, const Item&);

// What std::sort asks of a rule: never both ways round, "before" and "level with" each carry over.
bool isOrder(Rule less, const Windows& w, const std::vector<Item>& items) {
  auto level = [&](const Item& a, const Item& b) { return !less(w, a, b) && !less(w, b, a); };
  for (const Item& a: items) for (const Item& b: items) {
    if (less(w, a, b) && less(w, b, a)) return false;
    for (const Item& c: items) {
      if (less(w, a, b) && less(w, b, c) && !less(w, a, c)) return false;
      if (level(a, b) && level(b, c) && !level(a, c)) return false;
    }
  }
  return true;
}

void is(bool ok, const char* what) {
  if (ok) return;
  std::printf("FAILED: %s\n", what);
  std::exit(1);
}

} // namespace

int main() {
  // A page's window, one of another page nearer than the box, and the box, which belongs to the first.
  const Windows ring = {{-1, true, 0, 0.90f}, {-1, true, 0, 0.95f}, {0, true, 0, 0.98f}};
  const std::vector<Item> three = {{0, false}, {1, false}, {2, false}};
  is(!isOrder(before, ring, three), "the rule before 0260 goes round in a ring here");
  is(isOrder(now, ring, three), "three windows are in a real order");
  is(now(ring, {2, false}, {0, false}), "a box comes before its window");
  is(now(ring, {2, false}, {1, false}), "and with it before what lies behind that window");

  const Windows plain = {{-1, true, 0, 0.90f}, {-1, true, 0, 0.95f}, {-1, true, 1, 0.99f}, {-1, false, 5, 0.1f}};
  is(now(plain, {0, false}, {1, false}), "the nearer comes first");
  is(now(plain, {2, false}, {0, false}), "the keyboard comes before a nearer window");
  is(now(plain, {1, false}, {3, false}), "one not shown comes last");
  const Windows same = {{-1, true, 0, 0.9f}, {-1, true, 0, 0.9f}};
  is(now(same, {0, false}, {1, false}) && !now(same, {1, false}, {0, false}), "equally far: always the same one first");

  std::mt19937 random(260);
  int brokenBefore = 0;
  for (int round = 0; round < 3000; ++round) {
    Windows w;
    std::vector<Item> items;
    for (int i = 0; i < 7; ++i) {
      const int parent = i > 0 && random() % 2 ? static_cast<int>(random() % i) : -1;
      float depth = 0.90f + 0.01f * static_cast<float>(random() % 9);
      if (random() % 20 == 0) depth = std::numeric_limits<float>::quiet_NaN();
      if (random() % 20 == 0) depth = std::numeric_limits<float>::infinity();
      w.push_back({parent, random() % 6 != 0, random() % 5 == 0 ? 1 : 0, depth});
      items.push_back({i, false});
    }
    items.push_back({static_cast<int>(random() % 7), true});
    if (!isOrder(before, w, items)) ++brokenBefore;
    is(isOrder(now, w, items), "any windows are in a real order");
    const Item& pointer = items.back();
    for (int a = 0; a < 7; ++a) {
      for (int b = 0; b < 7; ++b) {
        if (w[a].visible && w[b].visible && belongsTo(w, a, b)) {
          is(now(w, {a, false}, {b, false}), "one that belongs to a window comes before it");
        }
      }
      if (!w[a].visible || !w[pointer.window].visible) continue;
      if (a == pointer.window) is(now(w, pointer, {a, false}), "a pointer comes before the window it is on");
      if (belongsTo(w, a, pointer.window)) is(now(w, {a, false}, pointer), "and after what belongs to that window");
    }
  }
  is(brokenBefore > 0, "the rule before 0260 fails among them too");
  std::printf("Order tests passed (the old rule was no order in %d of 3000)\n", brokenBefore);
  return 0;
}
