// Compile against the patched engine. No GL context or driver needed.
#include "gpu/command_buffer/common/bitbrowser_picture.h"
#include <cassert>

using Sample = gpu::WorldPictureSample;

int main() {
  Sample s;
  s.Draw(1);
  s.Flush();
  assert(s.Encode(0) == -1);
  for (int i = 0; i < 39; ++i) {
    s.Begin(7);
    s.Draw(2);  // Work before first XR draw doesn't split the picture.
    s.Flush();
    s.Draw(7);
    if (i == 0) {
      s.Draw(2);
      s.DiscardDepth(7);  // Too late.
      s.Draw(7);
      s.Draw(2);
      s.Draw(7);  // Twice in one picture counts once.
    }
    if (i == 1) {
      s.DiscardDepth(4);
      s.Flush();
      s.Draw(7);
    }
    if (i == 2) {
      s.DiscardDepth(7);
      s.Flush();
      s.Draw(8);
      s.Draw(7);
    }
    s.DiscardDepth(7);
    s.Draw(9);
    s.Flush();  // Handoff, no return.
    s.End();
  }
  auto c = Sample::Decode(s.Encode(20));
  assert(c.interrupted == 51);
  assert(c.target == 2 && c.flush == 2 && c.discarded == 1 && c.split == 3);
  assert(s.Encode(838) == -1);
  s = {};
  for (int i = 0; i < 39; ++i) {
    s.Begin(8);
    s.Draw(8);
    s.Draw(8);
    s.End();
  }
  assert(s.Encode(0) == 0);
  s.Begin(8);
  s.Draw(8);
  s.End();
  assert(s.Encode(0) == -1);
  s = {};
  for (int i = 0; i < 39; ++i) {
    s.Begin(7);
    s.Draw(7);
    s.DiscardDepth(7);
    s.Draw(6);
    s.Flush();
    s.Draw(7);
    s.End();
  }
  c = Sample::Decode(s.Encode(837));
  assert(c.target == 39 && c.flush == 39 && c.discarded == 39 && c.split == 39);
  assert(c.interrupted == 83700 / 39);
  assert(Sample::Decode(-1).split == -1);
}
