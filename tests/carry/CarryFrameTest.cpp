// Compile against the actual patched Wolvic header. No GL context or site required.
#include "CarryFrame.h"
#include <cassert>
#include <cstdio>
using crow::CarryFrame;

int main() {
  const CarryFrame::Rect left{0,0,.5f,1}, right{.5f,0,.5f,1};
  CarryFrame carry;
  using Owner = CarryFrame::Owner;
  assert(carry.owner() == Owner::Page); // B04 ordinary page and isolated late frame
  carry.observe(false, 0);
  assert(carry.owner() == Owner::Page);
  carry.observe(true, 12);
  assert(carry.owner() == Owner::Cover); // B01 tear down source
  assert(!carry.candidate(0,2048,1024,left,right));
  assert(!carry.candidate(1,0,1024,left,right));
  assert(!carry.candidate(1,2048,1024,left,{}));
  assert(!carry.candidate(1,2048,1024,left,left));
  assert(!carry.candidate(1,2048,1024,left,{.5f,0,.75f,1}));
  assert(carry.candidate(1,2048,1024,left,right));
  carry.acquired(false, 12.1); // spare handle with no new buffer
  assert(carry.owner() == Owner::Cover);
  carry.observe(true, 13);
  carry.observe(false, 14); // B03 granted, panel or waiting for page
  assert(carry.owner() == Owner::Cover);
  carry.acquired(true, 15); // valid dark imagery counts
  assert(carry.owner() == Owner::Page && carry.lastMs == 3000);
  assert(carry.rejected == 1 && carry.incomplete == 5);
  carry.observe(true, 16); // B02 another navigation
  carry.observe(false, 17);
  carry.acquired(false, 18); // old receiver
  assert(carry.owner() == Owner::Cover);
  carry.observe(true, 19); // redirect while waiting
  carry.observe(false, 20);
  carry.acquired(true, 21); // returning live source after cancel, or next fresh page
  assert(carry.owner() == Owner::Page && carry.accepted == 2);
  carry.observe(true, 22);
  carry.reset(); // Exit, suspension or tab closed
  assert(carry.owner() == Owner::Page);
  puts("CarryFrame tests passed");
}
