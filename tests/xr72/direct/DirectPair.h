// SPDX-License-Identifier: MIT
#ifndef BITBROWSER_DIRECT_PAIR_H_
#define BITBROWSER_DIRECT_PAIR_H_

#include <cstdint>
#include <pthread.h>
#include <unistd.h>

#if defined(BITBROWSER_PRIVATE_DIRECT) && BITBROWSER_PRIVATE_DIRECT && \
    defined(OCULUSVR) && defined(OPENXR) && defined(CHROMIUM) && CHROMIUM && !defined(STORE_BUILD) && \
    defined(__ANDROID__) && __ANDROID_API__ >= 26 && !defined(BITBROWSER_PRIVATE_EYE_TRIANGLE) && \
    !defined(BITBROWSER_PRIVATE_EYE_RECT)
#define BITBROWSER_DIRECT_EYES 1
#else
#define BITBROWSER_DIRECT_EYES 0
#endif

// Private suffix of the browser process's local VRExternalShmem. Never sent to
// a renderer. Both sides use the existing geckoMutex. An offer borrows the
// buffer and write fence from the locked WVR processing frame. Under this
// lock the shell takes its own AHB reference and duplicates the fd before use.
namespace bitbrowser {

struct DirectPair {
  enum class Phase : uint32_t { Idle, Offered, Reading, Rejected, Released, Drained, Lost };
  static constexpr uint32_t kVersion = 0x42585031;  // BXP1
  uint32_t version;
  Phase phase;
  uint64_t number;
  uintptr_t buffer;
  int write_fd;
  int read_fd;
  uint32_t generation;

  constexpr bool Offer(uint64_t id, uintptr_t image, int fence, uint32_t epoch) {
    if (version != kVersion || phase != Phase::Idle || !id || !image || fence < 0)
      return false;
    *this = {kVersion, Phase::Offered, id, image, fence, -1, epoch};
    return true;
  }

  constexpr bool Claim(uint64_t id, uint32_t epoch) {
    if (phase != Phase::Offered || id != number || generation != epoch)
      return false;
    phase = Phase::Reading;
    return true;
  }

  // Failure without a draw is safe. After a draw, a fence or a synchronous
  // drain is required, otherwise WVR must abandon this presentation.
  constexpr bool Complete(uint64_t id, Phase result, int fence = -1) {
    if (number != id || (result == Phase::Released) != (fence >= 0))
      return false;
    if (phase != Phase::Reading &&
        !(phase == Phase::Offered && result == Phase::Rejected))
      return false;
    if (result == Phase::Idle || result == Phase::Offered || result == Phase::Reading)
      return false;
    phase = result;
    read_fd = fence;
    buffer = 0;
    write_fd = -1;
    return true;
  }

  // A mismatched or premature ack is never permission to recycle the buffer.
  constexpr Phase Retire(uint64_t id, int& fence) {
    if (id != number || phase == Phase::Idle || phase == Phase::Offered || phase == Phase::Reading)
      return Phase::Lost;
    const Phase result = phase;
    fence = read_fd;
    read_fd = -1;
    Cancel(id);
    return result;
  }

  constexpr void Cancel(uint64_t id) {
    if (phase == Phase::Idle || id != number)
      return;
    if (read_fd >= 0)
      close(read_fd);
    *this = {version, Phase::Idle, 0, 0, -1, -1, 0};
  }
};

template <class Shared, class Action>
bool LockedPair(Shared* shared, Action action) {
  if (!shared || shared->size != static_cast<int32_t>(sizeof(Shared)) ||
      pthread_mutex_lock(&shared->geckoMutex) != 0)
    return false;
  const bool ok = action(shared->direct);
  pthread_mutex_unlock(&shared->geckoMutex);
  return ok;
}
}  // namespace bitbrowser
#endif
