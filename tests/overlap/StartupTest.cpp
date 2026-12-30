// SPDX-License-Identifier: MIT
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include "wolvic/browser/vr/wvr_api.h"
#include "wolvic/browser/vr/wvr_overlap.h"
#include "wolvic/browser/vr/wvr_overlap_waiter.h"
#include "wolvic/jni_headers/VRManager_jni.h"

using namespace mozilla::gfx;
static VRExternalShmem shared{};
static int attempts, wishes, taken;
static bool fail_start = true;

extern "C" decltype(pthread_create) __real_pthread_create;
extern "C" int __wrap_pthread_create(pthread_t* id, const pthread_attr_t* attrs,
                                     void* (*run)(void*), void* data) {
  ++attempts;
  return fail_start ? EAGAIN : __real_pthread_create(id, attrs, run, data);
}

intptr_t content::Java_VRManager_getExternalContext(JNIEnv*) { return reinterpret_cast<intptr_t>(&shared); }
int seen_lock(pthread_mutex_t*) { return 0; }
int seen_signal(pthread_cond_t*) { return 0; }
int seen_unlock(pthread_mutex_t* mutex) {
  if (mutex == &shared.geckoMutex && shared.geckoState.overlapWish) ++wishes;
  return 0;
}
int seen_wait(pthread_cond_t*, pthread_mutex_t*) {
  auto& display = shared.state.displayState;
  const auto& picture = shared.geckoState.layerState[0].layer_stereo_immersive;
  if (shared.geckoState.dropFrame) ++display.droppedFrameCount;
  display.lastSubmittedFrameId = picture.frameId;
  ++taken;
  return 0;
}

namespace wolvic {
struct Manager {
  WvrApi api;
  WvrApi* wvr_api_ = &api;
  std::unique_ptr<WvrOverlapWaiter> overlap_waiter_;
  std::unique_ptr<WvrOverlap> overlap_;
  uint64_t overlap_next_ = 1;
  WvrOverlapWaits overlap_waits_;
  struct News { void Run(std::unique_ptr<VRSystemState>) const {} };
  std::unique_ptr<int> get_frame_data_callback_;
  bool is_frame_submmitted_ = false;
  int delivered = 0, frame_id = 0;
  Manager* render_info = this;

  bool WebXrCanAnimateFrame() { return true; }
  bool OverlapCanStart() { return overlap_->CanStart(api.get_system_state().overlapAnswered); }
  bool SubmitFrameInternal(int) {
    return api.SyncState(is_frame_submmitted_, 7, gfx::Size(100, 50),
                         VRDisplayBlendMode::Opaque, ImmersiveXRSessionType::VR);
  }
  void Deliver() {
    ++delivered;
    assert(get_frame_data_callback_ && *get_frame_data_callback_ == delivered);
    get_frame_data_callback_.reset();
  }

#include "startup.inc"
};
}  // namespace wolvic

int main() {
  pthread_mutex_init(&shared.systemMutex, nullptr);
  pthread_cond_init(&shared.systemCond, nullptr);
  shared.state.displayState.isConnected = true;
  wolvic::Manager m;
  for (int visit = 1; visit <= 2; ++visit) {
    shared.state.overlapAllowed = true;
    m.Enter();
    for (int i = 0; i < 5; ++i) {
      m.is_frame_submmitted_ = i != 1;  // include one skipped picture
      const int next = m.delivered + 1;
      m.Request(std::make_unique<int>(next));
      if (wishes || m.overlap_ || m.overlap_waiter_ || m.delivered != next) {
        std::printf("FAIL after EAGAIN: %d wishes, %d frames delivered, expected %d\n", wishes, m.delivered, next);
        return 1;
      }
      assert(taken == next);  // also catches a second SyncState on the transition
      assert(attempts == visit);
    }
    m.api.ExitWebXR();
    assert(!shared.geckoState.presentationActive && !shared.geckoState.overlapWish);
  }
  // The same manager can overlap on the next visit when resources return.
  fail_start = false;
  m.Enter();
  m.Request(std::make_unique<int>(11));
  assert(attempts == 3 && wishes == 1 && m.overlap_ && m.overlap_waiter_);
  assert(shared.geckoState.overlapWish == m.overlap_->Wish());
  m.overlap_waiter_.reset();
  m.api.ExitWebXR();
  assert(!shared.geckoState.presentationActive && !shared.geckoState.overlapWish);
  pthread_cond_destroy(&shared.systemCond);
  pthread_mutex_destroy(&shared.systemMutex);
  std::puts("ok   EAGAIN: no wish, one handoff per request, normal exit and recovery next visit");
}
