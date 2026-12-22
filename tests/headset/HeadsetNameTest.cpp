// The headset's name for our own pages (chromium 0050): only a name on the list goes out.
#include <cstdio>

#include "wolvic/bitbrowser/nswp_headset.h"

int main() {
  int bad = 0;
  auto is = [&](const char* model, const char* answer) {
    if (bitbrowser::HeadsetAnswer(model) == answer) return;
    std::printf("FAIL \"%s\" -> %s\n", model, bitbrowser::HeadsetAnswer(model).c_str());
    ++bad;
  };
  is("Quest 3S", "{\"device\":\"Quest 3S\"}");
  is("Quest 3", "{\"device\":\"Quest 3\"}");
  is("Quest Pro", "{\"device\":\"Quest Pro\"}");
  is("Quest 2", "{\"device\":\"Quest 2\"}");
  for (const char* other : {"", "Quest", "Quest 3SX", "quest 3", " Quest 3", "A9210", "Quest 3\",\"x\":\"1"}) {
    is(other, "{\"device\":null}");
  }
  if (!bad) std::puts("headset name: 11 checks pass");
  return bad != 0;
}
