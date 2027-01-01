// SPDX-License-Identifier: MIT
#include "DirectPair.h"
#include <type_traits>

using Slot = bitbrowser::DirectPair;
using Phase = Slot::Phase;
static_assert(std::is_trivial_v<Slot> && std::is_standard_layout_v<Slot>);

constexpr bool lifetime() {
  Slot slot{};
  if (slot.Offer(1, 2, 3, 4)) return false;  // unadvertised peer
  slot.version = Slot::kVersion;
  if (slot.Offer(0, 2, 3, 4) || slot.Offer(1, 0, 3, 4) || slot.Offer(1, 2, -1, 4)) return false;
  if (!slot.Offer(1, 2, 3, 4) || slot.Offer(2, 3, 4, 5)) return false;
  if (slot.Claim(2, 4) || slot.Claim(1, 5)) return false;
  if (slot.Complete(1, Phase::Released, 6)) return false;
  if (!slot.Claim(1, 4) || slot.Claim(1, 4)) return false;
  int fence = -1;
  if (slot.Retire(1, fence) != Phase::Lost || slot.phase != Phase::Reading) return false;
  if (slot.Complete(2, Phase::Rejected) || slot.Complete(1, Phase::Released)) return false;
  if (!slot.Complete(1, Phase::Released, 6)) return false;
  if (slot.Complete(1, Phase::Released, 7) || slot.buffer || slot.write_fd != -1) return false;
  if (slot.Retire(2, fence) != Phase::Lost || fence != -1) return false;
  if (slot.Retire(1, fence) != Phase::Released || fence != 6) return false;
  if (slot.Retire(1, fence) != Phase::Lost) return false;
  return slot.phase == Phase::Idle && slot.read_fd == -1;
}

constexpr bool fallback() {
  Slot slot{};
  slot.version = Slot::kVersion;
  int fence = -1;
  if (!slot.Offer(12, 2, 3, 4) || !slot.Complete(12, Phase::Rejected)) return false;
  if (slot.Retire(12, fence) != Phase::Rejected || fence != -1) return false;
  if (!slot.Offer(13, 2, 3, 4) || !slot.Claim(13, 4)) return false;
  slot.Cancel(13);
  if (!slot.Offer(14, 2, 3, 5) || !slot.Claim(14, 5)) return false;
  if (slot.Complete(13, Phase::Released, 9)) return false;  // late shell reply on exit
  slot.Cancel(13);
  if (!slot.Complete(14, Phase::Drained) || slot.Retire(14, fence) != Phase::Drained) return false;
  if (!slot.Offer(15, 2, 3, 5) || !slot.Claim(15, 5)) return false;
  return slot.Complete(15, Phase::Lost) && slot.Retire(15, fence) == Phase::Lost &&
         slot.phase == Phase::Idle && fence == -1;
}
static_assert(lifetime());
static_assert(fallback());
