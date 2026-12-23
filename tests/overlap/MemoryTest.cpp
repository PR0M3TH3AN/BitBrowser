// SPDX-License-Identifier: MIT
// The engine against an app whose shared memory has another version or size: it must say so with
// the right numbers and leave the memory as it was.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "wolvic/browser/vr/wvr_api.h"
#include "wolvic/jni_headers/VRManager_jni.h"

using Memory = mozilla::gfx::VRExternalShmem;
static Memory shared;
static bool there = true;
static int told = 0;

intptr_t content::Java_VRManager_getExternalContext(JNIEnv*) { return there ? reinterpret_cast<intptr_t>(&shared) : 0; }
static void must(bool aTrue, const char* aWhat) {
  if (aTrue) return;
  std::printf("FAIL %s\n", aWhat);
  std::exit(1);
}
void content::Java_VRManager_onMemoryDiffers(JNIEnv*, int32_t aAppVersion, int32_t aAppSize, int32_t aVersion, int32_t aSize) {
  ++told;
  must(aAppVersion == shared.version && aAppSize == shared.size, "the app's numbers");
  must(aVersion == mozilla::gfx::kVRExternalVersion && aSize == sizeof(Memory), "the engine's numbers");
}

static void differs(int32_t aVersion, int32_t aSize) {
  shared.version = aVersion;
  shared.size = aSize;
  static unsigned char before[sizeof(Memory)];
  std::memcpy(before, &shared, sizeof(Memory));
  told = 0;
  must(!wolvic::WvrApi::MemoryFits() && told == 1, "another layout isn't noticed");
  wolvic::WvrApi::SetNavigationTransition(true);
  must(std::memcmp(before, &shared, sizeof(Memory)) == 0, "another layout is written to");
}

int main() {
  const int32_t version = mozilla::gfx::kVRExternalVersion, size = sizeof(Memory);
  pthread_mutex_init(&shared.geckoMutex, nullptr);
  pthread_cond_init(&shared.geckoCond, nullptr);
  differs(version - 1, size);
  differs(version, size - 8);
  differs(0, 0);
  told = 0;
  shared.version = version;
  shared.size = size;
  wolvic::WvrApi::SetNavigationTransition(true);
  must(told == 0 && shared.geckoState.navigationTransitionActive, "the same layout is refused");
  there = false;
  must(wolvic::WvrApi::MemoryFits() && told == 0, "no memory yet is taken for another layout");
  std::puts("ok   another version or size is noticed, told with its numbers, and nothing is written");
  return 0;
}
