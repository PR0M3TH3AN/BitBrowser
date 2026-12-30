// SPDX-License-Identifier: MIT
// The real ExternalVR.cpp with a made-up engine: leaving a world, and an engine that answers late (wolvic 0284).
#include "ExternalVR.h"
#include "VRBrowser.h"
#include "moz_external_vr.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

static int begun = 0, ended = 0;
#ifdef ANSWERS_LATER
namespace crow { void VRBrowser::OnEnterWebXR(const std::function<void()>& f) { ++begun; f(); } }
#else
namespace crow { void VRBrowser::OnEnterWebXR() { ++begun; } }
#endif
namespace crow { void VRBrowser::OnExitWebXR(const std::function<void()>& f) { ++ended; f(); } }

static void is(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "failed: %s\n", what); std::exit(1); } }
static void pause(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

struct Engine {
  mozilla::gfx::VRExternalShmem& data;
  uint64_t frame = 0;
  void say(bool session, bool picture = false) {
    pthread_mutex_lock(&data.geckoMutex);
    data.geckoState.presentationActive = session;
    data.geckoState.layerState[0].type = session ? mozilla::gfx::VRLayerType::LayerType_Stereo_Immersive
                                                 : mozilla::gfx::VRLayerType::LayerType_None;
    if (picture) data.geckoState.layerState[0].layer_stereo_immersive.frameId = ++frame;
    pthread_cond_signal(&data.geckoCond);
    pthread_mutex_unlock(&data.geckoMutex);
  }
};

int main() {
  auto vr = crow::ExternalVR::Create();
  Engine engine{*vr->GetSharedData()};
  // One round of the app, as BrowserWorld makes them. Whether it was in a world.
  const auto round = [&] {
    vr->PullBrowserState();
    const bool in = vr->IsPresenting();
    vr->SetCompositorEnabled(!in);
    return in;
  };
  const auto world = [&] { return round() && vr->WaitFrameResult() && vr->GetVRState() == crow::ExternalVR::VRState::Rendering; };
  const auto enter = [&] { engine.say(true, true); is(world(), "a world begins and draws"); };

  is(!round() && !begun, "flat at first");
  enter();
  vr->StopPresenting();
  engine.say(false);
  is(!round() && begun == 1 && ended == 1, "the usual way out: with the engine's answer");
  enter();
  pause(350);
  engine.say(true, true);
  is(world() && begun == 2, "the last leaving isn't held against the next world");

  vr->StopPresenting();
  is(round() && ended == 1, "a stalled engine has a moment to answer");
  pause(350);
  is(!round() && ended == 2, "then the person is out");
  engine.say(true, true);
  is(!round() && !round() && begun == 2, "a late picture of the old world brings nobody back");
  engine.say(false);
  is(!round() && !round() && ended == 2, "the late answer closes nothing again");
  enter();
  is(begun == 3, "and the next world begins");

  // The late answer and the next world between two looks of ours.
  vr->StopPresenting();
  pause(350);
  is(!round() && ended == 3, "out again, over a stalled engine");
  engine.say(false);
  pause(30);
  engine.say(true, true);
  int looks = 0;
  while (!round()) is(++looks < 3, "the world entered meanwhile is a new one, and counts");
  is(world() || world(), "it draws");
  is(begun == 4 && ended == 3, "begun once, and nothing closed");
  pause(350);
  engine.say(true, true);
  is(world() && begun == 4 && ended == 3, "it stays");

  // The same with an engine that answers at once and a page that comes straight back.
  vr->StopPresenting();
  engine.say(false);
  pause(30);
  engine.say(true, true);
  is(!round() && ended == 4, "the old world is over first");
  is(world() && begun == 5, "then the next one begins");
  pause(350);
  engine.say(true, true);
  is(world() && ended == 4, "and isn't taken for the old one later");

  // Nobody is left waiting for the engine's word: each of its pictures wakes one waiter, and that must be the app.
  std::thread soon([&] { pause(60); engine.say(true, true); });
  const auto from = std::chrono::steady_clock::now();
  is(round() && vr->WaitFrameResult(), "the next picture");
  is(std::chrono::steady_clock::now() - from < std::chrono::milliseconds(200), "it wakes the app");
  soon.join();
  std::puts("Leave tests passed");
}
