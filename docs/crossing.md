# Staying in VR through a door: the first version

Pieces 3 and 4 of the [roadmap](roadmap.md), written 2026-11-24. **Built on
2026-11-24 (`~/bitbrowser-build/apks/bitbrowser-crossing-v1-2026-11-24.apk`);
not yet run on a headset.** Everything below says what the code
does, not what it has been seen to do. The patch is committed locally as
`247f47828e` (engine) and `eecfd5c` (Wolvic) on branches named
`bitbrowser`.

## What it does

When a page holding a VR session sends the visitor to another page (a door),
BitBrowser:

1. **keeps the visitor in its own VR view.** The old page's session ends as
   it always does, but Wolvic's shell stays immersive and shows its waiting
   screen instead of dropping to its flat windows;
2. **gives the arriving page one VR session without a press.** That page
   hears `sessiongranted` on `navigator.xr`, the event the WebXR navigation
   proposal describes and the NSWP kit already listens for. Its first
   `requestSession("immersive-vr")` goes through with no press;
3. **gives up cleanly.** If the arriving page never asks (a flat page), the
   shell's windows come back 15 seconds after it has finished loading. If it
   asks and its session fails, after 15 more.

The session is not handed from one site to the other: each page has its own,
as the browser spec says (NSWP `browser/spec.md`, section 5).

## The rule: VR is never dropped between worlds (2026-12-08)

The owner: "I really never want a vr experience to be dropped between worlds.
Thats the entire point of bitbrowser. Never drop VR until the user exits VR
themselves." Since chromium patch 0006 this overrides the narrower rules
below:

- **A world still loading keeps the visitor in VR** (chromium 0045,
  2026-12-21). The 15-second limit used to start when the next page arrived,
  so a heavy world could drop the visitor to the flat window while it was
  still loading. It now starts once the page has finished loading. The owner
  was asked, "Should BitBrowser start the 15 seconds only once the world's
  page has finished loading: yes, or keep it as it is?", and told that a world
  that never finishes loading would keep them at the loading door until they
  press Menu. The answer: **"Yes, stay in VR"**. The door says how to leave
  after 2 seconds (wolvic 0123). If there is nothing left to wait for (the
  load was stopped, the page's frame or tab is gone), the 15 seconds start
  then. A page whose renderer stops is still handled as a world that crashed,
  now also when it is in a frame.
- **The door says where the visitor is going** (wolvic 0123). The next
  world's address at once, drawn by the browser and always there; the page's
  own name above it once the page has arrived; how far it has loaded; and
  after 2 seconds "Press Menu, then Go back" (or "then Leave VR" with nothing
  to go back to). Until the next page arrives, Go back stops the load and the
  world left is there again, still running. After that it goes to the page
  before.
- **Leave VR works at the loading door, whatever the next world does** (wolvic 0123, chromium
  0045). It used to end only a page's session, not the browser's own hold
  between two worlds, so at the loading door it did nothing and the old
  15-second limit covered for it. Now the headset side drops the hold at once,
  whatever the engine is doing, and the engine forgets the trip: the next page
  opens flat and can't bring the visitor back into VR without a press. Neither
  uses the command that stops a load, so it works even if Go back doesn't.
  **Known limit:** a world whose session is still running ends it at its next
  frame, as with any Leave VR. If that world has frozen, leaving waits for it;
  the headset's own Meta button is then the way out.
- **A world can hear that the visitor came back** (wolvic 0123). When Go back
  stops the load, the page left is still running, in the same session, and
  should put away whatever it drew for the trip (a tunnel, "Opening…"):
  - a page that left by itself (`location.assign`, a link) gets
    `navigateerror` on `window.navigation`, with an `AbortError`;
  - a page that used `nswp.navigate` gets its promise settled `false`, as when
    the visitor chooses to stay. It gets no `navigateerror`: the browser loads
    that door itself.

  Don't use the session's `visibilityState` for this: it also changes when a
  browser panel opens and closes with the next world still loading. Don't use
  a timer: a slow server looks the same. Stopping also ends the page's own
  downloads still under way (`fetch`, `XMLHttpRequest`), as any browser's stop
  button does, so ask for those again. A WebSocket stays open.
- **The headset taken off and put back on** (wolvic 0291). VR ends when it
  comes off, and the page is told, as before. Back on within ten minutes, and
  the page still in front, it gets `sessiongranted` once more and may start VR
  with no press, about a second after the flat window is seen. A world inside
  a frame isn't offered it: the grant goes to the page itself. Not tried on a
  headset.
- **Every navigation of the frame holding VR is carried,** whether the visitor
  pressed or the page went on its own (a redirect, a timed jump). The old
  press-only rule is kept as `--bitbrowser-xr-carry=gesture`.
- **A frame counts,** not only the page itself: a world inside a frame (like
  BitPortal's `/shell/`) carries VR to its next world.
- **A page that ends its own session is held in VR for 2 seconds.** If a door
  follows within that time, it is carried (steps 1 and 4 of the door test).
  If none does, the page meant to leave VR (a world's own Exit VR button),
  and the shell's windows come back.
- **The visitor's own exit is immediate:** the left Menu button, or the
  headset's own controls, end VR at once.

- **A page in between is shown, and VR goes on after it** (chromium 0007,
  2026-12-08). The first headset try found BitPortal's airlock (`/go/`)
  waiting behind the held VR view for its Continue press, which nobody could
  see. Now an arriving page that has loaded and not asked for VR within
  3 seconds is shown in the shell's window, where it can be read and
  pressed. It keeps its grant: the next navigation it makes itself within
  3 minutes (Continue, or an airlock going straight on) is carried, so the
  world after it arrives in VR. Address-bar and bookmark navigations are the
  visitor's own and are not carried this way.

- **The page in between is shown in VR, not flat** (chromium 0026, wolvic
  0052, 2026-12-15). The owner: "moving from site to site kicks me out of VR
  and i see the white screens then it pulls me back in by its self". An
  arrival that loads and doesn't ask for VR within 3 seconds is now shown as
  the browser's panel in the held VR view; the shell no longer drops to its
  flat windows. It keeps its grant and goes straight into VR when it asks. A
  page that needs the visitor can ask to be shown at once with
  `nswp.showArrival()` ([bridge.md](bridge.md)). After **15 seconds** (was 45;
  since chromium 0045 counted from the end of loading) with no request for VR,
  the page is shown in the flat window, unless it
  asked to be shown (then the visitor decides; Menu leaves VR). Until a new
  page first paints, its background is dark, never white. The log says
  `BitBrowser crossing: <from> -> <to>, back in VR after N ms`, `page shown in
  VR after N ms`, or `shown flat after N ms (no VR asked)`.

- **A world in a frame whose door moves the whole tab** (chromium 0009,
  next build). BitPortal's room inside `/shell/` calling `nswp.navigate`
  replaces the whole page, not its own frame; that is carried too.
- **A world you arrive at has its sound on** (chromium 0008). Chrome lets a
  page play sound only after a press on it, and inside VR there is none to
  give. The press at the door counts, so a world's music and voices start.
- **The microphone carries through a door** (chromium 0008). The owner:
  "making sure if mic is turned on for one world, that the setting also
  carries over into the next. Since BitPortals worlds are one place and share
  permissions like that. regardless of domain". If the visitor allowed the
  microphone in the world they leave through a door, the world they arrive at
  gets it without asking, and so on down a chain of doors. Only the
  permission carries: whether the microphone is on is the world's to decide
  (BitPortal's "Keep my microphone on between worlds"). It lasts until the
  browser closes, is never saved, and never comes from a page reached any way
  but a carried door. The camera does not carry.

- **A door that fails, or a world that crashes, keeps you in VR** (chromium
  0010, wolvic 0014, next build). A carried door that lands on an error page
  (no connection, a refused site), or the page in VR losing its renderer,
  used to bring the shell's windows back. Now the loading door stays and
  BitBrowser draws its own panel in VR, where the Airlock is drawn: "That
  door didn't open" (or "This world stopped"), with **Go back**, **Try
  again**, and the left Menu button to leave VR. With nowhere to go back to,
  the left button is **Leave VR**. A crashed page is first reloaded by the
  shell as before, carried into VR; the panel shows only if that doesn't
  bring the world back (it stops 3 times in 15 seconds, or no page takes VR
  in time). Until the visitor chooses, nothing ends VR: every load of the
  tab in the meantime is carried.
- **Going back stays in VR** (wolvic 0014, next build). In VR the left Menu
  button used to leave VR at once. When the page has one before it, Menu now
  asks on the browser's own panel: **Go back** (the page before arrives in
  VR, like any door) or **Leave VR**. Menu again stays. With no page before,
  Menu leaves VR at once as it did.
- **A frame's own storage carries through a door** (chromium 0010, next
  build). A frame of one site inside a world of another (BitLogin's, for
  example) gets storage split off for that world by Chromium. If the
  visitor lets it use its own storage (`document.requestStorageAccess`),
  BitBrowser remembers that for the pair of sites and carries it through
  every door, as with the microphone: in the next world the permission
  already reads as granted, so the frame isn't asked again and the visitor
  signs in once. It lasts until the browser closes and is never saved. It
  needs BitLogin's frame to ask for its storage; the Orchestrator has it.

What still ends VR without the visitor: a page in between that does not take
VR is shown flat until it goes on (the airlock), and a world's own Exit VR
button (after the 2-second hold).

**Facing after a door is the world's to fix.** The browser keeps the
visitor's real-world facing through a door; each world puts its spawn along
its own forward, so the visitor can arrive facing the wrong way. On an
arrival (`sessiongranted`), a world can read the head pose on its first
frame and turn its spawn to match. Suggested to the kit through the
Orchestrator, 2026-12-09.

## When it applies

- **Only the page's own top-level document being replaced,** while it holds
  the session. Not a frame inside a page, and not a same-page jump.
- **Only a navigation the visitor started themselves.** A door taken with the
  trigger counts: Chromium treats a trigger press in VR as a user action. A
  page sending the visitor elsewhere on its own does not get the carry. This
  is the safety rule until the browser's own Airlock exists (piece 5): the
  visitor's press at the door is the consent that their press at "Enter VR"
  used to be.
- **The grant belongs to the arriving page.** It lasts until that page asks
  once or is replaced, however long a heavy world takes to load. It is never
  moved to another page.
- **A switch for testing**, set on the browser's command line:
  `--bitbrowser-xr-carry=gesture` (the default, as above), `always` (also
  carries navigations a page starts on its own), `off` (upstream's
  behaviour: a press on every page).

## Immersive features on by default

Chromium's WebXR incubations are switched on (`WebXRIncubations`, as
`chrome://flags/#webxr-incubations`): frame-rate control, pose motion data,
image tracking and the spec-parity additions. Layers and plane detection are
on upstream already.

Not switched on, on purpose: the WebGPU binding, since Wolvic's XR device
doesn't offer it and a page would see the API and have every request
refused; and mesh detection, which has no source on this device.

## A bug fixed on the way

Wolvic's XR device replaced its session thread if a new session was asked for
while the old one was still stopping, and the old stop then removed the new
session. A carried door asks for the next session at exactly that moment.
Now a request that arrives during a stop waits for the stop to finish. This
is the same race upstream Chromium fixed for its OpenXR device (CL 8678613),
in Wolvic's own device.

## Where the code is

On local branches named `bitbrowser`, in `~/bitbrowser-build/chromium/src`
(on Wolvic's Chromium branch) and `~/bitbrowser-build/wolvic`. Nothing is
pushed: the forks are created after a crossing works on the headset.

| Part | Files |
|---|---|
| The message to the page | `device/vr/public/mojom/vr_service.mojom` (`VRServiceClient.OnSessionGranted`) |
| The page's side | `third_party/blink/renderer/modules/xr/xr_system.{idl,h,cc}`, `core/events/event_type_names.json5` |
| The grant | `content/browser/xr/service/xr_navigation_carry.{h,cc}` (new), `vr_service_impl.{h,cc}` |
| The embedder's say | `content/public/browser/xr_integration_client.{h,cc}`: two new hooks, upstream behaviour by default |
| The shell and the policy | `wolvic/browser/vr/wolvic_xr_integration_client.{h,cc}`, `wvr_api.{h,cc}` |
| The race | `wolvic/browser/vr/wvr_device.{h,cc}` |
| Features on | Wolvic `RuntimeImpl.java` |

Every change is marked `BitBrowser:` in a comment, so a rebase finds them.

## Trying it on the Quest

The acceptance test is the guided `/xr-test/` run, compared with run 36NOPX
on the stock Quest browser.

1. Install the build, open `https://gallery.bitblocks.network/xr-test/` in
   it, and start the guided run.
2. **What would show it works:** the doors taken while staying in VR arrive
   in VR with no press: step 2 (Gallery to Grove), step 3 (by the middle
   page) and step 5 (the same site). The log says `sessiongranted` a few
   milliseconds after the new page began. The stock browser carried only
   step 5.
3. **What it is not expected to do:**
   - steps 1 and 4, where the page leaves VR before taking the door: the
     session has to be running when the door is taken. The kit leaves it
     running when the browser offers `window.nswp.navigate`, which comes with
     piece 5;
   - steps 6 and 7, inside BitPortal's frame: frames are not carried, on
     purpose; `/shell/` steps aside in BitBrowser instead.
4. **What to watch for:** a flash of the flat windows between pages; the
   time from the new page starting to its first frame (the stock browser
   took about 50 ms within one site); whether twenty doors in a row stay
   stable; and anything odd in Wolvic's own interface afterwards.

## Known rough edges

- **45 seconds is a guess** for how long to wait for a page to ask. Long
  enough for a heavy world over a slow connection, long for a flat page.
  The headset will say.
- **The shell's waiting screen is Wolvic's own** (a spinner and the
  controllers), not an Airlock yet.
- **Wolvic's flat interface may notice the page change** (it resets a page's
  WebXR state as a new page starts). Whether that shows is for the headset
  to say.
- **Not built or run under Wolvic's tests,** and not tried on any device.

## First run on the headset: 5EKYYG (2026-12-08)

The guided `/xr-test/` run in BitBrowser (speechfix APK), on the owner's Quest 3S.
**The crossing works.**

| Step | Door | Expected | What happened |
|---|---|---|---|
| 1 | Another site, leaving VR first | Flat | Flat; no `sessiongranted` |
| 2 | Gallery to Grove, staying in VR | Carried | **Carried:** `sessiongranted` at 33 ms, first frame at 147 ms, no press |
| 3 | By a middle page (Tour), staying in VR | Carried | **Carried twice:** middle page first frame at 128 ms, Grove at 154 ms |
| 4 | Same site, leaving VR first | Flat | Flat, as expected (the owner answered "something else", unsure how to report flat) |
| 5 | Same site, staying in VR | Carried | **Carried:** granted at 54 ms, arrived at 173 ms |
| 6, 7 | Inside BitPortal's frame | Not carried | Not recorded |

The stock Quest browser carried only step 5 (run 36NOPX). Times are from the
arriving page starting to its first frame in VR; the stock browser's
same-site carry took about 50 ms.

Nothing unexpected in this run.
