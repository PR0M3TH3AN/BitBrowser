// Which layers are drawn when there are more than the headset draws (wolvic 0262).
#include "LayerRoom.h"
#include <cstdio>
#include <cstdlib>
using crow::LayerRoom;
using Asks = std::vector<LayerRoom::Ask>;

static void is(bool ok, const char* what) {
  if (ok) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  std::exit(1);
}
static int drawn(const Asks& asks, const std::vector<bool>& kept) {
  int all = 0;
  for (size_t i = 0; i < asks.size(); ++i) if (kept[i]) all += asks[i].layers;
  return all;
}

int main() {
  const LayerRoom::Ask panel{1, false, 0}, dot{1, true, 0};
  // Three windows with their bars, address bar, tab bar, dock, keyboard, a box and two dots.
  Asks room{panel, {1, false, 21}, {1, false, 22}, panel, {1, false, 31}, {1, false, 32}, panel, {1, false, 11},
            panel, panel, panel, panel, panel, dot, dot};
  const int others = 2;  // the sky and the eyes' picture
  is((int) room.size() + others == 17, "one more than the headset draws");
  auto kept = LayerRoom::Kept(room, others, 16);
  is(drawn(room, kept) + others == 16, "as many as it draws, and no fewer");
  is(kept[13] && kept[14], "both dots");
  is(!kept[5], "one bar goes, the one with the highest number");
  is(drawn(room, kept) == 14, "and nothing else");

  // A hand that points at nothing has no dot. The same bar stays away, so it doesn't blink.
  Asks one(room.begin(), room.end() - 1), none(room.begin(), room.end() - 2);
  is(!LayerRoom::Kept(one, others, 16)[5] && !LayerRoom::Kept(none, others, 16)[5], "the same bar with one dot or none");
  is(drawn(none, LayerRoom::Kept(none, others, 16)) == 12, "and only that one");

  // Another order of the same windows: still the same bar.
  Asks turned(room.rbegin(), room.rend());
  kept = LayerRoom::Kept(turned, others, 16);
  is(!kept[turned.size() - 1 - 5] && drawn(turned, kept) == 14, "whatever is nearer");

  // A tooltip goes before any bar, whatever their handles, and whether a hand has a dot or not.
  Asks tip(room);
  tip.erase(tip.begin() + 12);  // no box: all fit, until the tooltip comes
  for (auto& ask: tip) if (ask.spare) ask.spare = LayerRoom::Spare(1, 900 + ask.spare);
  is(drawn(tip, LayerRoom::Kept(tip, others, 16)) == 14, "three windows and the keyboard just fit");
  tip.push_back({1, false, LayerRoom::Spare(2, 5)});
  kept = LayerRoom::Kept(tip, others, 16);
  is(!kept.back() && drawn(tip, kept) == 14, "only the tooltip goes");
  is(LayerRoom::Spare(0, 7) == 0, "a window itself is never spare");

  // Two windows: everything is drawn.
  Asks two{panel, {1, false, 21}, {1, false, 22}, panel, {1, false, 11}, panel, panel, panel, panel, panel, dot, dot};
  is(drawn(two, LayerRoom::Kept(two, others, 16)) == (int) two.size(), "two windows, the keyboard and a box");

  // No bars left to leave out: the farthest goes, never a dot.
  Asks many(20, panel);
  many[0] = dot;
  many[19] = dot;
  kept = LayerRoom::Kept(many, others, 16);
  is(kept[0] && kept[19] && !kept[1] && kept[18] && drawn(many, kept) == 14, "the farthest, never a dot");
  is(drawn({dot, dot, dot, panel}, LayerRoom::Kept({dot, dot, dot, panel}, others, 4)) == 3, "too few places: only dots");
  is(LayerRoom::Kept({}, others, 16).empty(), "nothing open");

  // The menu in the room, and what stands on it: how many of them get a layer, one after the other.
  const auto sharp = [&](int panels, int takes) {
    int more = 0;
    while (more < 9 && LayerRoom::OneMore(panels + more, others, takes)) ++more;
    return more;
  };
  is(sharp(1 + 3, 16) >= 5, "one window with address bar, tab bar and dock: all of them");
  is(sharp(2 + 3 + 3, 16) == 3, "two windows with three bars: the menu, its page and the keyboard");
  is(sharp(3 + 5 + 3, 16) == 0, "three windows with five bars: painted, as before");
  is(sharp(0, 0) == 0 && sharp(0, 1) == 0, "nobody knows how many: painted");

  // Opened and closed twenty times: the same answers each time, and nothing is left behind.
  using Panels = std::vector<LayerRoom::Panel>;
  const auto fits = [&](const Panels& up, int parent) { return LayerRoom::Fits(up, parent, others, 16); };
  for (int windows = 1; windows <= 3; ++windows) {
    Panels up;
    const int shown = windows == 1 ? 4 : windows == 2 ? 8 : 11;
    for (int i = 0; i < shown; ++i) up.push_back({i, true, false, true, 0});
    up.push_back({50, true, false, true, 2});  // a tooltip
    const size_t before = up.size();
    for (int turn = 0; turn < 20; ++turn) {
      const bool list = turn == 7;  // once with the file list
      std::vector<bool> got;
      const auto put = [&](int handle, int parent, bool visible) {
        got.push_back(fits(up, parent));
        up.push_back({handle, got.back(), true, visible, 0});
      };
      put(100, 0, true);     // the menu
      put(101, 100, false);  // its keyboard, not shown yet
      put(102, 100, true);   // the page
      if (list) put(103, 100, true);
      const bool sharp = windows < 3;
      is(got[0] == sharp && got[1] == sharp && got[2] == sharp, "the menu, its keyboard and its page");
      is(!list || got[3] == (windows == 1), "the file list");
      up.resize(before);
    }
  }
  // Painted, a panel takes no place, but what comes in front of it is painted too, whatever the room.
  is(!fits({{100, false, true, true, 0}}, 0), "beside a painted panel of ours");
  is(!fits({{100, false, true, false, 0}}, 100), "on a painted one that isn't shown yet");
  is(fits({{100, false, true, false, 0}, {7, false, false, true, 0}}, 0), "a painted panel that isn't ours says nothing");

  Asks menu(8 + 3, panel);
  menu.insert(menu.end(), {{1, false, LayerRoom::Spare(2, 5)}, dot, dot});
  is(drawn(menu, LayerRoom::Kept(menu, others, 16)) == (int) menu.size(), "with as many as fit, a tooltip and both dots are still there");

  is(LayerRoom::Takes(16) == 16 && LayerRoom::Takes(64) == 16 && LayerRoom::Takes(8) == 8 && LayerRoom::Takes(0) == 1,
     "never more than 16, whatever the headset says");
  std::puts("Room tests passed");
}
