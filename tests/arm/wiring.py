#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""A panel out of sight (wolvic 0269): what the shell and the page's side must do, read in the source."""
import pathlib, re, sys

root = pathlib.Path(sys.argv[1]) / "app/src"
world = (root / "main/cpp/BrowserWorld.cpp").read_text()
java = root / "common/shared/com/igalia/wolvic"
page = (java / "ui/widgets/AgentsSurface.java").read_text()
menu = (java / "ui/widgets/VrMenuWidget.java").read_text()
activity = (java / "VRBrowserActivity.java").read_text()


def body(text, start):
    at = text.index(start)
    depth, i = 0, text.index("{", at)
    for j in range(i, len(text)):
        depth += {"{": 1, "}": -1}.get(text[j], 0)
        if not depth:
            return text[i:j + 1]
    raise SystemExit("no end: " + start)


def check(ok, what):
    if not ok:
        raise SystemExit("FAILED: " + what)


check(len(re.findall(r"ToggleWidget\([^;]*visible[^;]*;", world)) == 2 and
      all("Rests(" in m for m in re.findall(r"ToggleWidget\([^;]*visible[^;]*;", world)),
      "a later change of a hidden panel's widgets doesn't show them")
gone = body(world, "BrowserWorld::RestPanel(")
check(re.search(r"HandleMotionEvent\(0, controller\.index, jboolean\(true\), jboolean\(false\)", gone),
      "a press under way is broken off, not finished")
check("Gone(aHandle)" in body(world, "BrowserWorld::RemoveWidget("), "a closed window is forgotten")
rest, wake = body(page, "boolean rest()"), body(page, "void wake()")
check("setActive(false)" in rest and "setActive(true)" in wake, "the page is told it is hidden, and shown")
for lost in ("dispose", "conceal", "release", "close(", "loadUri", "clearSurface", "showing=null"):
    check(lost not in rest and lost not in wake, "the page, its words and its picture stay: " + lost)
check("chooser!=null" in rest and "popup!=null" in rest, "an approval or a file list has to be seen")
check("!isResting()" in body(menu, "boolean hasWorkspace()"), "a world's own question isn't sent to a hidden panel")
check("isResting()" in body(activity, "private int panelUnderQuestion()"), "an answer to the world brings nothing up")
check("coverWorld(false)" in body(activity, "void handlePanelRested("), "the world is told it has its view again")
check(re.search(r"@Keep\s+@SuppressWarnings\(\"unused\"\)\s+void handlePanelRested\(int aHandle, boolean aResting\)",
                activity) and '"(IZ)V"' in (root / "main/cpp/VRBrowser.cpp").read_text(),
      "native finds its method, or the app wouldn't start right")
print("Wiring checks passed")
