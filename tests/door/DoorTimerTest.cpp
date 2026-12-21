// Compile against the actual patched Wolvic header.
#include "DoorTimer.h"
#include <cassert>
#include <cstdio>
using crow::DoorTimer;

int main() {
  const int64_t ms = 1000000, s = 1000 * ms;
  DoorTimer door;
  assert(!door.arrived(1 * s)); // no door was opened
  // A press, held for a while, then the page leaves and the next world draws.
  door.trigger(true, 1 * s);
  door.trigger(true, 1 * s + 50 * ms);
  door.trigger(false, 1 * s + 90 * ms);
  door.left(1 * s + 200 * ms);
  assert(door.arrived(2 * s));
  assert(door.hadPress && door.pressToLeaveMs == 200 && door.leaveToFrameMs == 800);
  assert(!door.arrived(3 * s)); // reported once
  // Walked through: the last door's press isn't used again.
  door.left(4 * s);
  assert(door.arrived(5 * s) && !door.hadPress && door.leaveToFrameMs == 1000);
  // A press too long ago didn't open the door.
  door.trigger(true, 6 * s);
  door.trigger(false, 7 * s);
  door.left(17 * s);
  assert(door.arrived(18 * s) && !door.hadPress);
  // Leaving VR forgets a door that never opened.
  door.left(20 * s);
  door.reset();
  assert(!door.arrived(21 * s));
  std::puts("DoorTimer tests passed");
}
