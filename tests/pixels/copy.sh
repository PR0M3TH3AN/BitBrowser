#!/bin/sh
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: copy.sh PATCHED_CHROMIUM_SRC PATCHED_WOLVIC}
shell=${2:?supply patched Wolvic}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
cpp=$shell/app/src/main/cpp
vr=$src/wolvic/browser/vr
j=$shell/app/src/common/shared/com/igalia/wolvic
sed -e '/^import androidx.annotation/d' -e 's/android.os.Process.myPid()/1/' \
    -e '/^            log = follow(pid, line -> {/,/^            if (kept) {$/c\
            CopyTest.collect(readings, start);\
            if (clear.getAsBoolean()) {' "$j/utils/BitBrowserGpuTime.java" > "$out/BitBrowserGpuTime.java"
grep -q 'CopyTest.collect' "$out/BitBrowserGpuTime.java"
${JAVA_HOME:+$JAVA_HOME/bin/}javac -d "$out" "$out/BitBrowserGpuTime.java" "$here/CopyTest.java"
${JAVA_HOME:+$JAVA_HOME/bin/}java -ea -cp "$out" com.igalia.wolvic.utils.CopyTest

# The two headers must agree on the handoff. Run actual timer and clear
# branches against recording functions, including a mid-draw cancellation.
cat > "$out/layout.cc" <<'CPP'
#include <cstddef>
#include <cstdio>
#include "moz_external_vr.h"
int main() {
  using S = mozilla::gfx::VRSystemState;
  printf("%zu %zu %zu\n", sizeof(S), offsetof(S,copyTrial), offsetof(S,overlapAnswered));
}
CPP
for dir in "$cpp" "$vr"; do
  ${CXX:-g++} -std=c++17 -D__ANDROID__ -DCHROMIUM=1 -I "$dir" "$out/layout.cc" -o "$out/layout"
  "$out/layout" >> "$out/sizes"
done
test "$(sort -u "$out/sizes" | wc -l)" -eq 1
{
cat <<'CPP'
#include "CopyTrial.h"
#include <string>
#include <cassert>
static std::string events;
struct Timer {
  void Begin() { events += 'b'; }
  void End() { events += 'e'; }
} sBlitTimer;
#define VRB_GL_CHECK(x) x
#define GL_TRIANGLE_STRIP 5
#define GL_COLOR_BUFFER_BIT 0x4000
void glDrawArrays(int, int, int) {
  events += 'd';
  crow::CopyTrial::Set(!crow::CopyTrial::Active());
}
void glClear(int bits) { assert(bits == GL_COLOR_BUFFER_BIT); events += 'c'; }
void draw(bool copy_trial) {
CPP
sed -n '/^  if (copy_trial) {/,/^  }$/p' "$vr/wvr_graphics_delegate.cc"
sed -n '/^  const bool timeDraw = /,/^  if (timeDraw) sBlitTimer.End();/p' "$cpp/ExternalBlitter.cpp"
cat <<'CPP'
}
int main() {
  assert(!crow::CopyTrial::Active());
  draw(false);
  assert(events == "bde");
  draw(true);
  assert(events == "bdecd");
  assert(!crow::CopyTrial::Active());
}
CPP
} > "$out/copy.cc"
${CXX:-g++} -std=c++17 -Wall -Wextra -Werror -I "$cpp" "$out/copy.cc" -o "$out/copy"
"$out/copy"
test "$(grep -c 'get_system_state().copyTrial' "$vr/wvr_manager.cc")" = 2
grep -q 'm.system.copyTrial = crow::CopyTrial::Active()' "$cpp/ExternalVR.cpp"
grep -q 'info\[1\]->IsTrue()' "$src/wolvic/renderer/bitbrowser_nswp_bridge.cc"
grep -q 'IsGpuTimePage(render_frame_host().GetLastCommittedURL())' "$src/wolvic/bitbrowser/nswp_host.cc"
echo 'PASS copy choice, cancellation, state layout, clear and paired timer'
