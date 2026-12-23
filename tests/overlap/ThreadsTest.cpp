// SPDX-License-Identifier: MIT
// The engine's half of overlapped frames with real threads: its VR thread, its waiter, and a
// stand-in shell, through the real shared memory. Built with a thread checker.
#include <pthread.h>
#include <unistd.h>

#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <memory>
#include <mutex>
#include <random>
#include <thread>

#include "OverlapFrames.h"
#include "wolvic/browser/vr/wvr_api.h"
#include "wolvic/browser/vr/wvr_overlap.h"
#include "wolvic/browser/vr/wvr_overlap_waiter.h"
#include "wolvic/jni_headers/VRManager_jni.h"

using State = mozilla::gfx::VRSystemState;
static mozilla::gfx::VRExternalShmem shared;
intptr_t content::Java_VRManager_getExternalContext(JNIEnv*) { return reinterpret_cast<intptr_t>(&shared); }
void content::Java_VRManager_onMemoryDiffers(JNIEnv*, int32_t, int32_t, int32_t, int32_t) {
  std::puts("FAIL the engine takes the shared memory for another");
  std::exit(1);
}

static std::mutex queueLock;
static std::deque<uint64_t> queue;  // Android's picture queue: each picture's own stamp
static int shown = 0;

static void fail(const char* aWhy) {
  std::printf("FAIL %s\n", aWhy);
  std::fflush(stdout);
  _exit(1);
}

static void tellEngine(const State& aState) {
  pthread_mutex_lock(&shared.systemMutex);
  shared.state = aState;
  pthread_cond_broadcast(&shared.systemCond);
  pthread_mutex_unlock(&shared.systemMutex);
}

// The shell's one thread: answers wishes while it waits for a picture.
static void shellMain(int aSeed) {
  std::mt19937 random(aSeed);
  crow::OverlapFrames<uint64_t> kept;
  State state{};
  state.displayState.isConnected = true;
  state.overlapAllowed = true;
  uint64_t taken = 0;
  tellEngine(state);
  pthread_mutex_lock(&shared.geckoMutex);
  while (true) {
    const auto said = shared.geckoState;
    const auto& layer = said.layerState[0].layer_stereo_immersive;
    if (said.shutdown) break;
    if (kept.wanted(said.overlapWish)) {
      pthread_mutex_unlock(&shared.geckoMutex);
      kept.answer(said.overlapWish, said.overlapWish);
      state.overlapAnswered = said.overlapWish;
      state.sensorState.inputFrameID = said.overlapWish;
      tellEngine(state);
    } else if (layer.frameId != taken) {
      pthread_mutex_unlock(&shared.geckoMutex);
      taken = layer.frameId;
      if (random() % 4 == 0) usleep(random() % 200);
      uint64_t stamp = 0;
      {
        std::lock_guard<std::mutex> lock(queueLock);
        if (queue.size() != 1) fail("not exactly one picture in the queue");
        stamp = queue.front();
        queue.pop_front();
      }
      const uint64_t* position = kept.find(layer.inputFrameId);
      if (!position || *position != stamp) fail("a picture with another's position");
      ++shown;
      state.overlapFetched = layer.inputFrameId;
      tellEngine(state);
    } else {
      pthread_cond_wait(&shared.geckoCond, &shared.geckoMutex);
      continue;
    }
    pthread_mutex_lock(&shared.geckoMutex);
  }
  pthread_mutex_unlock(&shared.geckoMutex);
}

// One visit to VR on the engine's VR thread, left after a random number of frames.
static void visit(int aSeed) {
  std::mt19937 random(aSeed);
  pthread_mutex_lock(&shared.geckoMutex);
  shared.geckoState = {};
  pthread_mutex_unlock(&shared.geckoMutex);
  tellEngine(State{});
  queue.clear();
  std::thread shell(shellMain, aSeed + 1);
  {
    wolvic::WvrApi api;
    api.StartWebXR();
    wolvic::WvrOverlap overlap;
    std::mutex lock;
    std::condition_variable news;
    std::deque<std::unique_ptr<State>> posted;
    wolvic::WvrOverlapWaiter waiter(api.shmem(), [&](std::unique_ptr<State> aState) {
      std::lock_guard<std::mutex> guard(lock);
      posted.push_back(std::move(aState));
      news.notify_one();
    });
    api.OverlapWish(overlap.Wish());
    const int frames = 1 + random() % 60;
    int started = 0;
    bool page = false;
    while (started < frames) {
      std::unique_ptr<State> state;
      {
        std::unique_lock<std::mutex> guard(lock);
        if (!page && !overlap.CanStart(api.get_system_state().overlapAnswered) && !overlap.CanCopy()) {
          if (!news.wait_for(guard, std::chrono::seconds(20), [&] { return !posted.empty(); })) fail("it stopped for good");
        }
        if (!posted.empty()) {
          state = std::move(posted.front());
          posted.pop_front();
        }
      }
      if (state) {
        api.SetSystemState(*state);
        const uint64_t fetched = state->overlapFetched;
        if (fetched) {
          overlap.Fetched(fetched);
        }
      }
      if (page) {
        if (random() % 8 == 0) {
          overlap.Skipped();
        } else {
          overlap.Submitted();
          overlap.Drawn();
        }
        if (overlap.MayAsk()) api.OverlapWish(overlap.Wish());
        page = false;
      }
      if (overlap.CanCopy()) {
        const uint64_t number = overlap.Copied();
        {
          std::lock_guard<std::mutex> guard(queueLock);
          queue.push_back(number);
        }
        api.OverlapOffer(number, 7, gfx::Size(3360, 1760), mozilla::gfx::VRDisplayBlendMode::Opaque,
                         mozilla::gfx::ImmersiveXRSessionType::VR, overlap.MayAsk() ? overlap.Wish() : 0);
      }
      if (!page && overlap.CanStart(api.get_system_state().overlapAnswered)) {
        const uint64_t number = overlap.Start();
        if (api.get_system_state().sensorState.inputFrameID != number) fail("the page got another position than its number's");
        page = true;
        ++started;
      }
    }
    api.ExitWebXR();
  }
  pthread_mutex_lock(&shared.geckoMutex);
  shared.geckoState.shutdown = true;
  pthread_cond_broadcast(&shared.geckoCond);
  pthread_mutex_unlock(&shared.geckoMutex);
  shell.join();
}

int main() {
  shared.version = mozilla::gfx::kVRExternalVersion;
  shared.size = sizeof(shared);
  pthread_mutex_init(&shared.systemMutex, nullptr);
  pthread_mutex_init(&shared.geckoMutex, nullptr);
  pthread_cond_init(&shared.systemCond, nullptr);
  pthread_cond_init(&shared.geckoCond, nullptr);
  for (int i = 0; i < 300; ++i) visit(20261222 + i);
  std::printf("ok   300 visits with real threads, %d pictures shown\n", shown);
  return 0;
}
