// SPDX-License-Identifier: MIT
// What the shell says to the engine in today's way, against a stand-in engine. shell-today.txt is
// the record made before overlapped frames existed: with their switch off it must be the same.
#include <cstdio>
#include <functional>
#include <random>
#include <thread>

#include "ExternalVR.h"
#include "VRBrowser.h"
#include "moz_external_vr.h"
#include "vrb/Node.h"

using namespace crow;

void vrb::Node::RemoveFromParents() {}  // No scene here.

static mozilla::gfx::VRExternalShmem* shared;
static std::mt19937 random_(20261222);
static bool woke = false;
// What the shell's own thread says. The one that watches for a session's end (wolvic 0284) only looks; tests/vr-state has it.
static const std::thread::id shell = std::this_thread::get_id();
static int asleep = 0;                // the engine says nothing for this many sleeps
static std::function<void()> engine;  // what the engine does while the shell sleeps
static std::function<void()> left;

// The app may answer later (wolvic 0285). Here it does at once, so the record from before still holds;
// tests/vr-state has the late answers.
void VRBrowser::OnEnterWebXR(const std::function<void()>& aCallback) {
  std::puts("the app hears: VR begins");
  aCallback();
}
void VRBrowser::OnExitWebXR(const std::function<void()>& aCallback) {
  std::puts("the app hears: VR ends");
  left = aCallback;
}

static unsigned long long Sum(const void* aData, size_t aSize) {
  unsigned long long sum = 1469598103934665603ull;
  for (size_t i = 0; i < aSize; ++i) sum = (sum ^ static_cast<const unsigned char*>(aData)[i]) * 1099511628211ull;
  return sum;
}

int seen_lock(pthread_mutex_t* aMutex) {
  if (std::this_thread::get_id() != shell) return 0;
  if (shared && aMutex == &shared->geckoMutex) std::puts("look");
  woke = false;
  return 0;
}
int seen_wake(pthread_cond_t*) {
  woke = true;
  return 0;
}
int seen_unlock(pthread_mutex_t* aMutex) {
  if (std::this_thread::get_id() != shell) return 0;
  if (!shared || aMutex != &shared->systemMutex) return 0;
  const auto& said = shared->state;
  std::printf("say%s taken %llu ok %d dropped %llu suppress %d connected %d generation %u display %llx position %llx hands %llx\n",
              woke ? " (wakes)" : "", (unsigned long long) said.displayState.lastSubmittedFrameId,
              said.displayState.lastSubmittedFrameSuccessful, (unsigned long long) said.displayState.droppedFrameCount,
              said.displayState.suppressFrames, said.displayState.isConnected,
              (unsigned) said.displayState.presentingGeneration, Sum(&said.displayState, sizeof said.displayState),
              Sum(&said.sensorState, sizeof said.sensorState), Sum(&said.controllerState, sizeof said.controllerState));
  return 0;
}
int seen_timedwait(pthread_cond_t*, pthread_mutex_t*, const struct timespec*) {
  if (asleep > 0) {
    --asleep;
    std::puts("wait: in vain");
    return 110;
  }
  std::puts("wait: the engine speaks");
  engine();
  return 0;
}

static std::vector<Controller> Hands(int aRound) {
  std::vector<Controller> all(3);
  for (int i = 0; i < 2; ++i) {
    Controller& c = all[i];
    c.enabled = aRound % 17 != i;
    c.immersiveName = i ? "right" : "left";
    c.leftHanded = i == 0;
    c.type = device::MetaQuest3;
    c.deviceCapabilities = device::Position | device::Orientation | device::GripSpacePosition;
    c.numButtons = 4;
    c.numAxes = 2;
    c.immersivePressedState = random_() % 16;
    c.immersiveTouchedState = random_() % 16;
    c.selectActionStartFrameId = aRound;
    c.transformMatrix = vrb::Matrix::Translation(vrb::Vector(aRound * 0.01f, i, -1));
    c.immersiveBeamTransform = c.transformMatrix;
    if (aRound % 40 > 20) {
      c.mode = ControllerMode::Hand;
      c.handJointTransforms.assign(mozilla::gfx::kHandTrackingNumJoints + 1, c.transformMatrix);
      c.handJointRadii.assign(mozilla::gfx::kHandTrackingNumJoints + 1, 0.01f);
    }
  }
  return all;
}

int main() {
  ExternalVRPtr vr = ExternalVR::Create();
  shared = vr->GetSharedData();
  auto& said = shared->geckoState;
  auto& layer = said.layerState[0].layer_stereo_immersive;
  uint64_t frame = 0;
  engine = [&] {
    said.dropFrame = random_() % 9 == 0;
    if (said.dropFrame) return;
    said.layerState[0].type = mozilla::gfx::VRLayerType::LayerType_Stereo_Immersive;
    layer.frameId = ++frame;
    layer.textureHandle = 7;
    layer.textureSize.width = 3360;
    layer.textureSize.height = 1760;
  };
  for (int session = 0; session < 3; ++session) {
    std::printf("== session %d\n", session);
    said = {};
    said.presentationActive = true;
    vr->PullBrowserState();
    vr->SetCompositorEnabled(false);
    for (int round = 0; round < 200; ++round) {
      if (round == 3) engine();
      if (round == 50) asleep = 3;
      if (round == 100) said.navigationTransitionActive = true;
      if (round == 104 && session == 1) vr->ReleaseHold();
      if (round == 108) said.navigationTransitionActive = false;
      if (round == 110) engine();
      if (round == 140) vr->OnPause();
      if (round == 143) vr->OnResume();
      if (round == 190) vr->StopPresenting();
      // As the browser's frame loop does each round (BrowserWorld::TickImmersive).
      vr->PullBrowserState();
#ifdef OVERLAP_KNOWN
      vr->AllowOverlap(false);
      if (vr->IsOverlapped()) std::puts("FAIL overlapped with the switch off");
#endif
      const bool cover = round >= 100 && round < 110;
      if (cover) vr->PushFramePoses(vrb::Matrix::Identity(), Hands(round), round);
      const bool got = vr->WaitFrameResult(cover);
      int32_t handle = 0, width = 0, height = 0;
      device::EyeRect one, two;
      vr->GetFrameResult(handle, width, height, one, two);
      vr->PushFramePoses(vrb::Matrix::Translation(vrb::Vector(0, 1.6f, round * 0.1f)), Hands(round), round);
      std::printf("round %d: %d state %d frame %llu picture %d %dx%d, still %d live %d\n", round, got,
                  static_cast<int>(vr->GetVRState()), (unsigned long long) vr->GetFrameId(), handle, width, height,
                  vr->StillPresentingFrame(), vr->IsPageSessionLive());
      if (said.dropFrame) engine();  // the page's next frame
    }
    said = {};
    vr->PullBrowserState();
    vr->SetCompositorEnabled(true);
    if (left) left();
  }
  return 0;
}
