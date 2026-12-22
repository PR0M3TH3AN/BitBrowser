// Whose speed test is running (chromium 0051): a page can end only its own.
#include <cstdio>

#include "wolvic/bitbrowser/nswp_load_owner.h"

int main() {
  int bad = 0, line = 0;
  auto is = [&](bool ok) {
    ++line;
    if (!ok) std::printf("FAIL check %d\n", line), ++bad;
  };
  int a = 0, b = 0;
  bitbrowser::LoadOwner test;
  is(!test.Is(&a) && !test.End(&a));  // no test: nothing to step, end or take along
  test.Start(&a);
  is(test.Is(&a) && !test.Is(&b));
  is(!test.End(&b) && test.Is(&a));  // b only took a reading, and goes
  test.Start(&b);                    // b's takes the place of a's
  is(!test.Is(&a) && !test.End(&a) && test.Is(&b));  // a ends, or goes
  is(test.End(&b) && !test.Is(&b));
  is(!test.End(&b));  // b goes after its end
  test.Start(&a);
  test.Start(&a);
  is(test.End(&a) && !test.End(&a));
  if (!bad) std::printf("speed test's owner: %d checks pass\n", line);
  return bad != 0;
}
