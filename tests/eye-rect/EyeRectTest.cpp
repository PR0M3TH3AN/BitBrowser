// Compile only. The private renderer's actual rectangle and release state.
#include "EyeRectTrial.h"

static_assert(BITBROWSER_RECT_TRIAL == EXPECT_TRIAL);

#if EXPECT_TRIAL
#include <climits>
using namespace crow::eye_trial;
struct UV { float mX, mY, mWidth, mHeight; };
constexpr UV left{0, 0, .5f, 1}, right{.5f, 0, .5f, 1};
static_assert(WholePair(2016, 1056, left, right));
static_assert(!WholePair(2015, 1056, left, right));
static_assert(!WholePair(2016, 1056, right, left));
static_assert(!WholePair(0, 1056, left, right));
static_assert(!WholePair(2016, 1056, left, UV{.5f, 0, .4f, 1}));

constexpr auto choose(uint32_t w, uint32_t h) {
  return Select(w, h, 1680, 1760, 1680, 1760);
}
constexpr bool maps(uint32_t w, uint32_t h) {
  const Rect r = choose(w, h);
  return r.smaller() && r.width == int(w) && r.height == int(h) &&
      2*r.x + r.width == 1680 && 2*r.y + r.height == 1760;
}
static_assert(maps(840, 880) && maps(1008, 1056) && maps(1260, 1320));
static_assert(!choose(839, 880).smaller() && !choose(819, 858).smaller());
static_assert(!choose(1680, 1760).smaller() && !choose(3360, 3520).smaller());
static_assert(!choose(0, 0).smaller() && !choose(UINT_MAX, UINT_MAX).smaller());
static_assert(!choose(840, 882).smaller());  // different aspect
static_assert(!choose(861, 902).smaller());  // odd margin
static_assert(!Select(840, 880, 1680, 1760, 1682, 1760).smaller());

constexpr bool repeat() {
  Image a{}, b{};
  a.drawing = b.drawing = choose(1008, 1056);
  a.finish(true);
  b.finish(true);
  if (!a.changedOnSubmit() || !b.changedOnSubmit() || a.changedOnSubmit()) return false;
  // No image in a round, then a successful full-size menu on only one eye.
  if (a.released.x != 336 || b.released.y != 352) return false;
  a.finish(true);
  b.finish(false);
  if (!a.changedOnSubmit() || b.changedOnSubmit()) return false;
  if (a.released.orFull(1680, 1760).width != 1680 || b.released.width != 1008) return false;
  b.drawing = choose(840, 880);
  b.finish(false);
  if (b.released.width != 1008 || b.drawing.smaller()) return false;
  b.finish(true);
  if (b.released.smaller()) return false;
  a.drawing = choose(840, 880);
  a.finish(true);
  a = {};
  return !a.released.smaller();
}
static_assert(repeat());
#endif
