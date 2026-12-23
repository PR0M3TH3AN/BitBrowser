// SPDX-License-Identifier: MIT
// What the engine says to the shell in today's way of handing over frames, written down line by
// line against a stand-in shell. today.txt is the record made before overlapped frames existed:
// with their switch off, the record must be the same.
#include <pthread.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#include "wolvic/browser/vr/wvr_api.h"
#include "wolvic/jni_headers/VRManager_jni.h"

static mozilla::gfx::VRExternalShmem shared;
static bool signaled = false;
static int slow = 0;           // how many times the shell wakes the engine for nothing
static bool goesAway = false;  // the shell stops presenting instead of taking the frame

intptr_t content::Java_VRManager_getExternalContext(JNIEnv*) { return reinterpret_cast<intptr_t>(&shared); }
void content::Java_VRManager_onMemoryDiffers(JNIEnv*, int32_t, int32_t, int32_t, int32_t) {
  std::puts("FAIL the engine takes the shared memory for another");
  std::exit(1);
}

int seen_lock(pthread_mutex_t* mutex) {
  if (mutex == &shared.systemMutex) std::puts("look");
  signaled = false;
  return 0;
}

int seen_signal(pthread_cond_t*) {
  signaled = true;
  return 0;
}

int seen_unlock(pthread_mutex_t* mutex) {
  if (mutex != &shared.geckoMutex) return 0;
  const auto& said = shared.geckoState;
  const auto& layer = said.layerState[0].layer_stereo_immersive;
  std::printf("say%s presenting %d door %d drop %d type %d blend %d session %d frame %llu handle %llu size %dx%d "
              "left %g %g %g %g right %g %g %g %g\n",
              signaled ? " (wakes)" : "", said.presentationActive, said.navigationTransitionActive, said.dropFrame,
              static_cast<int>(said.layerState[0].type), static_cast<int>(said.blendMode),
              static_cast<int>(said.sessionType), static_cast<unsigned long long>(layer.frameId),
              static_cast<unsigned long long>(layer.textureHandle), static_cast<int>(layer.textureSize.width),
              static_cast<int>(layer.textureSize.height), layer.leftEyeRect.x, layer.leftEyeRect.y,
              layer.leftEyeRect.width, layer.leftEyeRect.height, layer.rightEyeRect.x, layer.rightEyeRect.y,
              layer.rightEyeRect.width, layer.rightEyeRect.height);
  return 0;
}

// The engine sleeps: here the shell does its part.
int seen_wait(pthread_cond_t*, pthread_mutex_t*) {
  auto& display = shared.state.displayState;
  if (slow > 0) {
    --slow;
    std::puts("wait: woken for nothing");
    return 0;
  }
  if (goesAway) {
    goesAway = false;
    display.suppressFrames = true;
    std::puts("wait: the shell stops presenting");
    return 0;
  }
  display.isConnected = true;
  display.suppressFrames = false;
  if (shared.geckoState.dropFrame) ++display.droppedFrameCount;
  display.lastSubmittedFrameId = shared.geckoState.layerState[0].layer_stereo_immersive.frameId;
  std::puts("wait: the shell took it");
  return 0;
}

int main() {
  shared.version = mozilla::gfx::kVRExternalVersion;
  shared.size = sizeof(shared);
  shared.state.displayState.isConnected = false;
  wolvic::WvrApi api;
  std::mt19937 random(20261222);
  for (int session = 0; session < 3; ++session) {
    std::printf("== session %d\n", session);
    slow = session;
    shared.state.displayState.suppressFrames = true;
    api.StartWebXR();
    gfx::Size size(3360, 1760);
    for (int frame = 0; frame < 200; ++frame) {
      if (frame == 50) slow = 30;  // a long stall
      if (frame == 80) size = gfx::Size(2688, 1408);
      if (frame == 120) wolvic::WvrApi::SetNavigationTransition(true);
      if (frame == 125) wolvic::WvrApi::SetNavigationTransition(false);
      if (frame == 150) goesAway = true;
      if (frame == 170) ++shared.state.displayState.presentingGeneration;
      const bool drawn = random() % 10 != 0;
      const bool synced = api.SyncState(drawn, drawn ? 7 : 0, size, mozilla::gfx::VRDisplayBlendMode::Opaque,
                                        mozilla::gfx::ImmersiveXRSessionType::VR);
      api.PullSystemState();
      std::printf("frame %d: %d, new presentation %d\n", frame, synced, api.PresentingGenerationChanged());
    }
    if (session == 1) wolvic::WvrApi::SetNavigationTransition(true);
    api.ExitWebXR();
  }
  return 0;
}
