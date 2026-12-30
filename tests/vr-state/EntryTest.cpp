// SPDX-License-Identifier: MIT
// The real ExternalVR.cpp with a made-up engine and an app that takes its time (wolvic 0285).
#include "ExternalVR.h"
#include "VRBrowser.h"
#include "moz_external_vr.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

// What the app has been asked, to be answered when the test says so.
static std::vector<std::function<void()>> in, out;
void crow::VRBrowser::OnEnterWebXR(const std::function<void()>& f) { in.push_back(f); }
void crow::VRBrowser::OnExitWebXR(const std::function<void()>& f) { out.push_back(f); }

static void is(bool ok, const char* what) { if (!ok) { std::fprintf(stderr, "failed: %s\n", what); std::exit(1); } }

int main() {
  using State = crow::ExternalVR::VRState;
  auto vr = crow::ExternalVR::Create();
  auto& data = *vr->GetSharedData();
  uint64_t frame = 0;
  const auto say = [&](bool session, bool picture) {
    pthread_mutex_lock(&data.geckoMutex);
    data.geckoState.presentationActive = session;
    data.geckoState.layerState[0].type = session ? mozilla::gfx::VRLayerType::LayerType_Stereo_Immersive
                                                 : mozilla::gfx::VRLayerType::LayerType_None;
    if (picture) data.geckoState.layerState[0].layer_stereo_immersive.frameId = ++frame;
    pthread_cond_signal(&data.geckoCond);
    pthread_mutex_unlock(&data.geckoMutex);
  };
  const auto held = [&] { return data.state.displayState.suppressFrames; };
  const auto round = [&] {
    vr->PullBrowserState();
    const bool there = vr->IsPresenting();
    vr->SetCompositorEnabled(!there);
    if (there) vr->WaitFrameResult();
    return vr->GetVRState();
  };

  // The app is being put aside, and doesn't answer: rounds go on, so that what it waits for can come.
  say(true, true);
  const auto from = std::chrono::steady_clock::now();
  for (int i = 0; i < 100; ++i) is(round() == State::Loading, "the loading room, as long as the app is busy");
  is(std::chrono::steady_clock::now() - from < std::chrono::milliseconds(200), "and no round waits for it");
  is(in.size() == 1 && held(), "asked once, and the engine is held");
  in[0]();
  is(!held() && round() == State::Rendering, "the app has answered: the world is drawn");

  // Cut short: put aside before the app knew of the world. It asks for the way out, and answers.
  say(false, false);
  is(round() == State::NotPresenting && out.size() == 1 && held(), "over");
  out[0]();
  is(!held(), "the engine may go on");
  say(true, true);
  is(round() == State::Loading && in.size() == 2, "the next begins");
  vr->StopPresenting();
  in[1]();
  is(round() == State::Loading, "on its way out it is never drawn");
  say(false, false);
  is(round() == State::NotPresenting && out.size() == 2 && held(), "flat");
  for (int i = 0; i < 20; ++i) is(round() == State::NotPresenting, "and it stays flat until somebody asks again");
  is(in.size() == 2, "nothing begins by itself");

  // The next world is there before the last one's end was answered.
  say(true, true);
  is(round() == State::Loading && in.size() == 3, "begun");
  out[1]();
  is(held() && round() == State::Loading, "the last one's late answer doesn't let it go on");
  in[2]();
  is(!held() && round() == State::Rendering, "its own does");
  in[1]();
  is(!held() && round() == State::Rendering && in.size() == 3 && out.size() == 2, "an old one changes nothing");
  std::puts("Entry tests passed");
}
