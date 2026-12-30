# SPDX-License-Identifier: MIT
"""As a world begins, the render thread waits for nobody. Argument: the patched Wolvic source root."""
import re
import sys
from pathlib import Path

root = Path(sys.argv[1])
java = (root / "app/src/common/shared/com/igalia/wolvic/VRBrowserActivity.java").read_text()
cpp = (root / "app/src/main/cpp/ExternalVR.cpp").read_text()
jni = (root / "app/src/main/cpp/VRBrowser.cpp").read_text()


def body(text, start):
    at = text.index(start)
    i = text.index("{", at)
    depth = 0
    for end in range(i, len(text)):
        depth += {"{": 1, "}": -1}.get(text[end], 0)
        if not depth:
            return text[i:end + 1]
    raise SystemExit("no end: " + start)


def check(ok, what):
    if not ok:
        raise SystemExit("failed: " + what)


check("void onEnterWebXR(long aCallback)" in java, "the app can answer as a world begins")
enter = body(java, "void onEnterWebXR(long aCallback)")
leave = body(java, "void onExitWebXR(long aCallback)")
for name, text in (("begins", enter), ("ends", leave)):
    check(not re.search(r"\bwait\(|\bawait\(|\bjoin\(|synchronized|\.get\(\)", text), "no waiting as a world " + name)
pause = enter[enter.index("++mVrTurn;"):]
steps = [pause.find("mWindows.isPaused()) queueRunnable(mExitImmersive)"), pause.find("mWindows.pauseCompositor()"),
         pause.find("queueRunnable(() -> runCallbackNative(aCallback))")]
check(steps == sorted(steps) and 0 <= pause.find("runOnUiThread(") < steps[0], "the app stops its windows, and then says so")
check("final int turn = ++mVrTurn;" in leave and "!mWindows.isPaused() && turn == mVrTurn" in leave,
      "windows aren't started again in the next world")
turns = body(cpp, "ExternalVR::SetCompositorEnabled(bool aEnabled)")
check(turns.count("suppressFrames = false") == 1 and "if (!m.turn.Answered(turn)) return;" in turns and
      "OnEnterWebXR(answer)" in turns and "OnExitWebXR(answer)" in turns, "the engine goes on only at the app's latest answer")
wait = body(cpp, "ExternalVR::WaitFrameResult(")
check(wait.index("m.turn.Entering()) return !aCover;") < wait.index("while (true)") and
      "!m.turn.Entering()" in body(cpp, "ExternalVR::IsOverlapped()"), "until then no picture is taken and none waited for")
check('kOnEnterWebXRSignature = "(J)V"' in jni, "Java's method is found")
print("Entry wiring passed")
