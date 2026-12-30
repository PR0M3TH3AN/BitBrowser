#!/bin/sh
# Host regression for the transition from ordinary to overlapped frames.
# sh tests/overlap/startup.sh <patched chromium/src>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: startup.sh <chromium/src>}
vr="$src/wolvic/browser/vr"
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT

# Compile the manager's actual decision and handoff without linking Chromium.
# Leave Mojo task dispatch, graphics allocation and the delivery of frame data
# to the small host stand-ins. A parked request never reaches Deliver().
{
  sed -n '/^  bool overlap_start_failed_ = /p' "$vr/wvr_manager.h"
  sed -n '
    /^void WvrManager::StartWebXRPresentation(/,/^}/ {
      /exit_vr_callback_ = /,/ConnectPresentingService(/ {
        /exit_vr_callback_ = /c\  void Enter() {
        /ConnectPresentingService(/c\  }
        p
      }
    }
    /^void WvrManager::GetFrameData(/,/^}/ {
      /  EndOverlapIfDone();/,/^}/ {
        /  EndOverlapIfDone();/i\  void Request(std::unique_ptr<int> callback) {
        /    if (overlap_ \&\& !webxr_\.HaveAnimatingFrame()/,/    return;/c\    return;
        p
      }
    }
    /^void WvrManager::WebXrTryStartAnimatingFrame(/,/^  \/\/ Provide the renderer/ {
      s/WvrManager:://
      /  DCHECK(IsOnWvrThread());/,/frame_id = webxr_\.StartFrameAnimating();/c\    auto* frame_data = this;
      /    overlap_->Start();/,/^    }$/c\    std::abort();
      /^  \/\/ Provide the renderer/c\    Deliver(); }
      p
    }
    /^void WvrManager::StartOverlap(/,/^}/ {
      s/WvrManager:://
      /  auto news = base::BindPostTask(/,/weak_ptr_factory_\.GetWeakPtr()/c\  News news;
      p
    }
    /^void WvrManager::EndOverlapIfDone(/,/^}/ {
      s/WvrManager:://
      p
    }
  ' "$vr/wvr_manager.cc"
} > "$out/startup.inc"

compile() {
  "${CXX:-g++}" -std=c++20 -O1 -pthread -D__ANDROID__ -Wno-deprecated-declarations \
    -I "$here/stubs" -I "$src" -I "$out" "$@"
}
compile -include "$here/seen.h" -c "$vr/wvr_api.cc" -o "$out/api.o"
compile "$here/StartupTest.cpp" "$out/api.o" "$vr/wvr_overlap_waiter.cc" \
  -Wl,--wrap=pthread_create -o "$out/startup"
"$out/startup"
