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
closed = body(world, "BrowserWorld::RemoveWidget(")
check(-1 < closed.index("Gone(aHandle)") < closed.index("ShowResting(aHandle)") < closed.index("m.widgets.erase"),
      "closed out of sight, it is forgotten, and what hung on it can be seen again")
rested = body(activity, "void handlePanelStands(")
rest, wake = body(page, "boolean rest()"), body(page, "void wake()")
check("setActive(false)" in rest and "setActive(true)" in wake, "the page is told it is hidden, and shown")
for lost in ("dispose", "conceal", "release", "close(", "loadUri", "clearSurface", "showing=null"):
    check(lost not in rest and lost not in wake, "the page, its words and its picture stay: " + lost)
check("chooser!=null" in rest and "popup!=null" in rest, "an approval or a file list has to be seen")
check("!isResting()" in body(menu, "boolean hasWorkspace()"), "a world's own question isn't sent to a hidden panel")
check("isResting()" in body(activity, "private int panelUnderQuestion()"), "an answer to the world brings nothing up")
check("coverWorld(false, false)" in rested, "the world is told it has its view again")
check(re.search(r"@Keep\s+@SuppressWarnings\(\"unused\"\)\s+void handlePanelStands\(int aHandle, int aStands, int aSaid\)",
                activity) and '"(III)V"' in (root / "main/cpp/VRBrowser.cpp").read_text(),
      "native finds its method, or the app wouldn't start right")
check(rested.index("aSaid != mPanelSaid") < rested.index("wake()") and "said = ++mPanelSaid" in activity,
      "an answer that comes too late is known as one")
check("mVrMenu.close()" in body(activity, "private void onPresentingImmersiveChange("), "leaving a world closes a hidden panel too")
check("detachWorkspace(this)" in rest, "the keyboard doesn't hang on a hidden panel")
check(page.count("tellSeen();") >= 4 and "setPanelMustBeSeen(false)" in body(page, "void dispose()"),
      "native knows beforehand what has to be seen")
tick = body(world, "BrowserWorld::TickImmersive()")
overlapped = body(world, "BrowserWorld::TickOverlapped()")
check(tick.count("ShareHands(") == 2 and "if (!handsShared) ShareHands" in tick and
      all("ClearWebXR" not in t and "HideHeldPresses" not in t for t in (tick, overlapped)),
      "the hands are shared once each time they were read")
for t, pushed in ((tick, "PushFramePoses("), (overlapped, "AnswerWish(")):
    places = [m.start() for m in re.finditer(re.escape(pushed), t)]
    check(all("ShareHands(" in t[:p][-420:] for p in places) and places, "and before the page hears of them")
push = body((root / "main/cpp/ExternalVR.cpp").read_text(), "ExternalVR::PushFramePoses(")
check(re.search(r"NoPlace \? 0 :", push) and "ControllerMode::Hand && controller.worldSees == WorldSees::All" in push and
      "worldSees" not in push[:push.index("continue;")], "a hand without a place stays in the list, a bare one too")
front = body(world, "BrowserWorld::SetImmersivePanel(")
check(-1 < front.find("wornBy = -1") < front.find("m.immersivePanelHandle = aHandle"),
      "closed on an arm and opened before the eyes, it isn't on the arm")
share = body(world, "BrowserWorld::ShareHands(")
follow = body(world, "BrowserWorld::FollowArm()")
draw = body(world, "BrowserWorld::DrawImmersiveWithPanel(")
steps = [follow.index("m.ArmOf(m.armSide, grip)"), follow.index("m.armStand.Frame("), follow.index("m.immersivePanelAnchor = "),
         follow.rindex("m.rootWebXRInterstitial->SetTransform(m.immersivePanelAnchor)")]
check(steps == sorted(steps) and -1 < share.index("FollowArm()") < share.index("UpdateImmersivePanelInput()") and
      "FollowArm" not in draw and "PlaceOn" not in draw,
      "in each picture: the arm, the window's place, the hands against it, then what is drawn")
check("if (aSaid) m.armFollow.Open()" in front, "only the app's asking is an asking")
hands = body(world, "BrowserWorld::State::UpdateImmersivePanelInput()")
check("!AllNumbers(aim)" in hands and "if (AllNumbers(dot))" in hands and
      "AllNumbers(controller.immersiveBeamTransform)" in body(world, "BrowserWorld::State::PlaceImmersiveControllers()") and
      "AllNumbers(head)" in body(world, "BrowserWorld::State::BeforeTheEyes()"),
      "no window, no beam and no dot from a place that isn't a number")
check("CountsWhereItWas(pressed, wasPressed, isTarget(controller.widget) ? controller.widget : 0" in hands and
      "if (hit && !whereItWas) {" in hands and "} else if (whereItWas) {" in hands,
      "a press ends where it began, also when the ray has slipped over the page")
cover = body(activity, "private void coverWorld(")
check("worldCovered(aUp)" in cover and "setBrowserPanelUp(aBlurred)" in cover and "coverWorld(true, aStands == 1)" in rested,
      "with the window on an arm the world goes on in view")
menu = (java / "ui/widgets/BitMenuView.java").read_text() if "java" in globals() else next(root.rglob("BitMenuView.java")).read_text()
check(menu.count("offArm();") == 2 and "if(panel==null) offArm();" in menu, "the menu's own pages don't go with an arm")
# The keys on an arm (wolvic 0273).
keys = (java / "ui/widgets/KeyboardWidget.java").read_text()
view = (java / "ui/views/CustomKeyboardView.java").read_text()
check(keys.count("mKeyboardView.setKeyboard(") == 1 and "mKeyboardView.setKeyboard(" in body(keys, "private void setKeys("),
      "no page of keys comes up on an arm without being placed for it")
check(rested.index("mVrMenu.stands(aStands == 2)") < rested.index("mVrMenu.wake()"), "first where it stands, then that it is seen")
check("m.armFollow.InFront()" in body(world, "BrowserWorld::PanelInFront(") and "m.armFollow.Anew()" in body(world, "BrowserWorld::PanelForArm("),
      "the bar's two buttons reach the arm")
check("mWidgetPlacement.width=" not in page.replace("mWidgetPlacement.width==", ""), "the page keeps its width: an app tells its keys by that")
check(page.count("mWidgetPlacement.height=now") == 1, "one place changes the page's height")
check("panelInFrontNative" in world and "native void panelInFrontNative(boolean" in activity, "native has the method")
check("keysBack=keysUp || keysBack" in rest and "fit();" in wake, "what was up as it went is up as it comes")
follow = body(world, "BrowserWorld::FollowArm(")
went = body(follow, "if (RestPanel(panel)) {")
check("m.armFollow.LetGo();" in went and "return;" in went and follow.count("m.armFollow.LetGo();") == 1 and follow[follow.index(went) + len(went):].split("}")[0].count("return") == 0,
      "a squeeze gives the hand back only if the window really went")
check("m.panelRest.Ended();" in body(world, "BrowserWorld::StartFrame("), "a session's end clears what had to be seen")
check(body(world, "BrowserWorld::RemoveWidget(").count("m.panelRest.Gone(aHandle);") == 1, "every window that goes says so")
turns = body(world, "BrowserWorld::State::TurnWrists(")
check("controller.immersivePressedState != 0" in turns, "a hand that holds something of the world's isn't turned")
shares = body(world, "BrowserWorld::ShareHands(")
check(shares.count("m.TurnWrists();") == 3 and shares.rindex("m.TurnWrists();") > shares.rindex("m.WithoutWindow();")
      and shares.index("m.TurnWrists();", shares.index("m.KeepFromWorld(controller, share.Ours()")) > 0, "turned last, when what is pressed is the world's")
external = (root / "main/cpp/ExternalVR.cpp").read_text()
check("worldTurn" in body(external, "ExternalVR::PushFramePoses(") and external.count("worldTurn") == body(external, "ExternalVR::PushFramePoses(").count("worldTurn"),
      "only what the page gets is turned")
check(world.count("worldTurn") == turns.count("worldTurn"), "nothing of ours goes by it")
over, tick = body(world, "BrowserWorld::TickOverlapped("), body(world, "BrowserWorld::TickImmersive(")
check(over.count("m.hangs.Round(") == 1 and tick.count("m.hangs.Round(") == 1, "counted once a round, both ways")
check("!m.hangs.Hangs())" in over and "|| m.hangs.Hangs())" in tick, "a world that hangs isn't waited for: the window follows the arm in every round")
check("if (ours || (!picture && !answered))" in over and over.index("m.device->LocateOwn(ours)") < over.index("ShareHands(false);", over.index("LocateOwn")),
      "with nothing asked for, the hands are read all the same")
inter = body(world, "BrowserWorld::TickWebXRInterstitial(")
check("if (!covering && m.wasWebXRRendering && m.SeeThrough()) {" in inter and inter.index("m.SeeThrough()") < inter.index("m.flight.begin("), "no stars over the real room, but between two worlds as ever")
check("m.hangs.Reset();" in body(world, "BrowserWorld::StartFrame("), "over with the session")
check("PanelPlaces{m.immersivePanelHandle, m.wornPanel, m.wornBy, m.armPanel}.Gone(aHandle);" in body(world, "BrowserWorld::RemoveWidget("),
      "a window that is removed keeps no hand")
print("Wiring checks passed")
