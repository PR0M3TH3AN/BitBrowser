#include "WorldRefresh.h"
#include <cassert>
#include <initializer_list>
#include <vector>

using Rates=std::vector<float>;
static Rates trial(bool on, bool quest, bool vr, const Rates& available, bool accepted) {
  Rates asked;
  crow::RequestWorldRefresh(on, quest, vr, available, 72.f, [&](float hz) {
    asked.push_back(hz);
    return accepted;
  });
  return asked;
}
int main() {
  const Rates both{72,80,90,120};
  assert(trial(false,true,true,both,true)==Rates{72});
  assert(trial(true,false,true,both,true)==Rates{72});
  assert(trial(true,true,false,both,true)==Rates{72});
  assert(trial(true,true,true,{72,80,120},true)==Rates{72});
  assert(trial(true,true,true,both,true)==Rates{90});
  assert(trial(true,true,true,both,false)==Rates({90,72}));
  assert(trial(true,true,true,{},true).empty());
  Rates ordinary;
  crow::RequestWorldRefresh(true, false, true, both, 90.f, [&](float hz) {
    ordinary.push_back(hz); return false;
  });
  assert(ordinary==Rates{90});
}
