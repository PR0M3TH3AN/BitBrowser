// SPDX-License-Identifier: MIT
// Where the shared memory's parts lie: the engine and the shell each have a copy of the header.
#include <cstddef>
#include <cstdio>
#include "moz_external_vr.h"
using namespace mozilla::gfx;
#define AT(type, field) std::printf(#type "." #field " %zu\n", offsetof(type, field))
int main() {
  std::printf("%zu %zu %zu\n", sizeof(VRExternalShmem), sizeof(VRSystemState), sizeof(VRBrowserState));
  AT(VRExternalShmem, state);
  AT(VRExternalShmem, geckoState);
  AT(VRSystemState, sensorState);
  AT(VRSystemState, controllerState);
  AT(VRSystemState, overlapAnswered);
  AT(VRSystemState, frameWokeAt);
  AT(VRSystemState, frameAskedAt);
  AT(VRSystemState, framePacedAt);
  AT(VRSystemState, frameSentAt);
  AT(VRBrowserState, dropFrame);
  AT(VRBrowserState, layerState);
  AT(VRBrowserState, overlapWish);
}
