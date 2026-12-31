// Compile-only checks of the actual XR layer's decision to ask for a reading.
#include "gpu/command_buffer/common/bitbrowser_foveation.h"

namespace {
using namespace gpu;

constexpr bool CheckLayer() {
  BitBrowserFoveationProbe probe;
  // A full-size shared image may arrive before the 75% request takes effect.
  if (probe.Begin(3, false) || probe.Begin(0, true) || probe.Refused(3))
    return false;
  if (!probe.Begin(3, true) || probe.Begin(3, true))
    return false;
  // A confirmed incomplete framebuffer stays off for this layer alone.
  probe.Incomplete(3, true, false);
  if (!probe.Refused(3) || !probe.Refused(2) || probe.Refused(0))
    return false;
  BitBrowserFoveationProbe next;
  if (next.Refused(3) || !next.Begin(3, true)) return false;
  next.Incomplete(3, true, true);  // context reset
  next.Incomplete(2, false, false);  // no framebuffer status
  if (next.Refused(3)) return false;
  next.Incomplete(6, true, false);
  return next.Refused(6) && next.Refused(7) && !next.Refused(3);
}
static_assert(CheckLayer());
static_assert(BitBrowserFoveationHeldLevel(0, 3) == -1);
static_assert(BitBrowserFoveationHeldLevel(1, 3) == 3);
static_assert(BitBrowserFoveationHeldLevel(
                  BitBrowserFoveationAnswer(false, kBitBrowserFoveationNoExtension), 3) == 0);
}  // namespace

#include "third_party/blink/renderer/platform/graphics/gpu/bitbrowser_foveation_check.h"

namespace {
using blink::BitBrowserTestPicture;
constexpr BitBrowserTestPicture full{3360, 1760, 4, {}};
constexpr BitBrowserTestPicture scaled{2520, 1320, 4, {}};
static_assert(full != scaled);
static_assert(scaled == BitBrowserTestPicture{2520, 1320, 4, {}});
static_assert(scaled != BitBrowserTestPicture{2520, 1320, 2, {}});
static_assert(scaled != BitBrowserTestPicture{2520, 1320, 4, {0.1f, 0, 0, 0}});
}  // namespace
