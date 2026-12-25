# The trusted panel over the world: milestone 1

[TODO](TODO.md) item 1, started 2026-11-25 at the owner's word ("VR is not an
additional feature. It is the entire point"). **Built; not run on a
headset.** Everything below says what the code does, not what it has been
seen to do.

## What milestone 1 does

While a page is in VR and opens a window (a sign-in page, for example):

- **The window becomes a panel in front of the visitor,** 1.38 m wide, laid
  out at 1104 by 676 CSS pixels, as our menu over a world is. The page can't
  choose the size. (Until wolvic 0187 it was 480 by 760.) Before this, Wolvic put the new window in place of the VR page in the
  same window, which hid the page and most likely ended its session.
- **The VR page keeps drawing behind it.** Each frame is drawn in order: the
  page's picture, then the panel, then the controllers. So the hands and
  controllers are always over the panel (the owner's rule), and the panel is
  always over the world.
- **The controllers point at the panel, not the world,** while it is up. The
  world gets no buttons, triggers or sticks in that time: its input is
  cleared before every frame it is sent.
- **It closes** when its page calls `window.close()` (BitLogin's page does
  when it's done), or when the visitor presses the left controller's
  **Menu button**, which no page ever receives. While the panel is up, that
  press closes it instead of being Back.
- **It closes with the session.** If the VR session ends, the panel goes with
  it.

## Close (wolvic 0187)

- **Close** stands in the bar above a window that a page opened. Closing is
  never a yes to anything the page asked.
- **BitLogin's window is asked first,** by Close and by the Menu button alike.
  While a payment is on its way its page holds a `beforeunload` handler, and
  only then. The window then stays, five minutes at most, and the bar says
  "BitLogin is still finishing. Close again in a moment." If its page gives no
  answer within 1.5 seconds, the window goes: silence is never taken for a
  payment. If it goes that way, or a door or BitAgents takes its place, a
  payment finishes out of sight.
- **The asking is an ordinary load of `about:blank`,** for the engine's
  `DispatchBeforeUnload` closes a tab whatever the page answers. The page's
  `pagehide` runs, so the world that opened it hears how things stand.
- **Any other site's window closes at once.** A site can't keep it there.
- **One window in front of the other** (wolvic 0189): a window opened by a
  page in a panel, or by the world while a panel is up, stands in front. The
  panel waits beneath it and is back when it closes. A second window of the
  same page takes the first one's place. A door closes all of them. If VR
  ends, the window goes to the flat browser and the panel stays as a tab.
- **A trigger still held** as a panel closes is not the world's press
  (`tests/hold`).

## Not in milestone 1

- **The address and lock** drawn by the browser above the panel.
- **The secret** the visitor chooses once.
- **Holding Menu** to bring up the browser's own layer.
- **Sharp text.** The panel is drawn into the VR frame so the hands can be
  drawn over it. A separate OpenXR layer would be sharper but would sit over
  the hands. Whether the text is readable this way is the first thing to look
  at on the headset.
- **Typing.** Whether Wolvic's keyboard appears over a running session is
  unknown.

## Where the code is

All in Wolvic, no engine change: commit `f622a10` on the local `bitbrowser`
branch, copied as `patches/wolvic/0002-…patch`.

| Part | Files |
|---|---|
| The panel | `ui/widgets/ImmersivePanelWidget.java` (new) |
| Sending the window there instead | `ui/widgets/WindowWidget.java` (`onStackSession`), `WidgetManagerDelegate.java`, `VRBrowserActivity.java` |
| Drawing, input, the Menu button | `main/cpp/BrowserWorld.{h,cpp}` (`DrawImmersiveWithPanel`, `UpdateImmersivePanelInput`), `main/cpp/VRBrowser.{h,cpp}` |

APK: `~/bitbrowser-build/apks/bitbrowser-panel-m1-2026-11-25.apk` (SHA-256
begins `a70b5c91810ac16b`). It also carries the crossing and WebXR
incubations.

## Trying it

Nothing live opens a window from inside VR today. `/xr-test/` has no such
case, and the kit deliberately won't open BitLogin's window in a headset
until a browser says it can show one (`nswp.can("windows")`, not built yet).
So:

1. **The test page in this repo,** `tests/panel/index.html`: enter VR, pull
   the trigger, and it opens a window with some text, a text box and a Close
   button, while the room behind changes colour over time. It needs to be
   served over https to run. Publishing it anywhere is the owner's word.
2. **Or a case on `/xr-test/`**, asked of the NSWP session, which owns that
   page.

**What would show it works:** the window appears in front of you; the
colour behind it keeps changing; the controllers are drawn over the window;
the trigger presses its Close button; Menu closes it; and back in the room,
the page's own controls work again.

**What to note:**

- whether the text is readable;
- whether the panel is where you'd expect, or too high, low, near or far;
- whether the VR page's session survives the window opening (its log says
  `visibility:` or `ended`);
- anything Wolvic's flat interface does on the way.

## Known unknowns

- **Whether Chromium keeps the VR page's session alive** while another page
  in the same browser has focus. The page may be told it is "visible-blurred",
  which keeps it drawing; it may also be paused.
- **Where the panel appears.** It is placed the way Wolvic's own VR waiting
  screen is placed, which should be right in a session, but immersive mode
  measures height differently from Wolvic's normal mode.
- **Whether the controllers are drawn at all** during a session. Wolvic
  normally draws none then (the page draws its own); the panel's frame draws
  Wolvic's controller models, which may show in their last state.
- **Pages that open several windows.** One panel at a time; a second window
  replaces the first.
- **A carried door while the panel is up.** The panel belongs to the page
  that opened it, and isn't closed when that page navigates.
