// Exercise the actual Blink test lifetime with a clock we can advance.
#include <cassert>
#include <cstdio>

#include "base/time/time.h"
#include "third_party/blink/public/platform/bitbrowser_world_frame.h"

using Frame = blink::BitBrowserWorldFrame;
static void Present(Frame::Route route = Frame::Route::kBase,
                    Frame::Resolve resolve = Frame::Resolve::kInPlace) {
  Frame layer;
  layer.route = route;
  layer.resolve = resolve;
  Frame::AddLayer(layer);
  Frame::FrameDone(true);
}

int main() {
  int owner, other;
  assert(Frame::MostFoveation() == 2);
  assert(!Frame::SetTestFoveation(6, &owner));
  Present(Frame::Route::kProjection);
  assert(!Frame::SetTestFoveation(6, &owner));
  Present(Frame::Route::kBase, Frame::Resolve::kCopy);
  assert(!Frame::SetTestFoveation(7, &owner));
  Present();
  for (int level = 0; level <= 7; ++level) {
    assert(Frame::SetTestFoveation(level, &owner));
    assert(Frame::MostFoveation() == level);
  }
  assert(!Frame::SetTestFoveation(-1, &owner));
  assert(!Frame::SetTestFoveation(8, &owner));
  Frame::EndTestFoveation(&other);
  assert(Frame::MostFoveation() == 7);
  Frame::EndTestFoveation(&owner);
  assert(Frame::MostFoveation() == 2);
  assert(Frame::SetTestFoveation(6, &owner));
  base::clock_seconds += 599;
  Present();
  assert(Frame::SetTestFoveation(7, &owner));
  ++base::clock_seconds;
  assert(Frame::MostFoveation() == 2);
  assert(!Frame::SetTestFoveation(7, &owner));
  Frame::VrEnded();
  assert(!Frame::SetTestFoveation(6, &owner));
  Present();
  assert(Frame::SetTestFoveation(7, &owner));
  Frame::SetMostFoveation(3);
  assert(Frame::MostFoveation() == 3);
  assert(!Frame::SetTestFoveation(6, &owner));
  Frame::VrEnded();
  Present();
  assert(Frame::SetTestFoveation(6, &owner));
  Frame::VrEnded();
  assert(Frame::MostFoveation() == 3);
  Frame::SetMostFoveation(7);
  assert(Frame::MostFoveation() == 0);
  Present();
  base::clock_seconds += 3;
  assert(!Frame::SetTestFoveation(7, &owner));
  std::puts("Foveation session tests passed");
}
