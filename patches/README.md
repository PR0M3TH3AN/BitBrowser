# BitBrowser's patches

A copy of every change BitBrowser makes to the engine and the app, kept here
so that no work lives only on one laptop (NSWP fleet rule 15). Until the two
forks exist, these files are the record; the working copies are on local
branches named `bitbrowser` in `~/bitbrowser-build`.

| Folder | Applies to | Base |
|---|---|---|
| `chromium/` | [Igalia/wolvic-chromium](https://github.com/Igalia/wolvic-chromium), branch `wolvic` | `2b07fb4280`, Chromium 150.0.7871.93 |
| `wolvic/` | [Igalia/wolvic](https://github.com/Igalia/wolvic) | `5e1069d` |

Apply with `git am` on a checkout of the base, for example:

```bash
cd ~/bitbrowser-build/chromium/src && git switch -c bitbrowser 2b07fb4280 && git am ~/Documents/GitHub/BitBrowser/patches/chromium/*.patch
```

What each patch does: [../docs/crossing.md](../docs/crossing.md) (the
crossing), [../docs/trusted-panel.md](../docs/trusted-panel.md) (the panel),
[../docs/bridge.md](../docs/bridge.md) (`window.nswp` and the Airlock),
[../docs/arrival.md](../docs/arrival.md) (bringing your settings through a
door: chromium 0003, wolvic 0004), [../docs/brand.md](../docs/brand.md)
(name, package, icon, home page and room: wolvic 0005; launch logo and the
home page's door to BitPortal's Cyberspace: wolvic 0006),
[../docs/debug-log.md](../docs/debug-log.md) (the test build's log over
Wi-Fi: wolvic 0007, 0008; the /shell/ reload loop: chromium 0004, wolvic 0008),
Cyberspace as the default search engine (wolvic 0009), a clean launch with the
home page's door straight into VR (chromium 0005, wolvic 0010), start on the home
page (wolvic 0011): [../docs/brand.md](../docs/brand.md); VR never dropped between
worlds (chromium 0006), and a page in between shown with VR carried on after it
(chromium 0007), sound and the microphone through a door with a quieter engine
(chromium 0008), a world in a frame moving the whole tab (chromium 0009): [../docs/crossing.md](../docs/crossing.md); the loading door, the
user agent, a single quieter test log and no thumbnail errors (wolvic 0012), no false manifest error (wolvic 0013):
[../docs/brand.md](../docs/brand.md), [../docs/debug-log.md](../docs/debug-log.md);
a failed door or a crash staying in VR, Back in VR, and a frame's storage
carried through doors (chromium 0010, wolvic 0014): [../docs/crossing.md](../docs/crossing.md);
questions, the file picker and the Airlock's countdown in VR, and settings the
browser keeps itself (wolvic 0014): [TODO.md](../docs/TODO.md), [../docs/arrival.md](../docs/arrival.md);
the VR panels the right size and in front of the visitor, with the hands where
they are (wolvic 0015; found on the headset: each panel was a grey wall);
a press on a VR panel counting where the pointer last was (wolvic 0016);
a door walked into in VR opening, and a Nostr-address door going through the
portal's Airlock (chromium 0011, wolvic 0017); `nswp.navigate` answering
false when a door won't open, and the world `visible-blurred` under the
browser's panels (chromium 0012, wolvic 0018); a blurred world's
controllers taken away rather than frozen (chromium 0013); doors straight
through by default, the microphone carried, and the panel pointer along the
aim pose (wolvic 0019); each crossing's timings in the log (chromium 0014);
settings in VR, the kit's hands, 72 Hz and the microphone asked at the start
(wolvic 0020); the headset's photos and videos in the file picker (wolvic
0021); a door someone else chose (`ask: true`) always shows the Airlock
(chromium 0015, wolvic 0022); the headset's photos listed in the picker
(the storage permission kept), the headset's own picker, downloaded apps
handed to the installer, and the keyboard's path logged (wolvic 0023); the
microphone and saved sign-ins without a question by default, and no hidden
leave-page question in VR (wolvic 0024); `nswp.can("windows")` answered, the
world's hands back after a panel, and logs for refused VR, permissions and new
windows (chromium 0016); a window over a world kept if VR ends, typed into with
the keyboard under it, its address drawn above it, Back into VR no longer
refused, and a closing window returning to its world (wolvic 0025); BitBrowser's
own welcome at first launch in place of Wolvic's terms, its licences in
Settings, and its logo where Wolvic's was (wolvic 0026); no controller screen
before the first world (wolvic 0027); dev builds named as such, with the drop
page opened beside the home page (wolvic 0028); Tabs in ☰, and a dev build's
two windows evenly side by side (wolvic 0029); a page granted one way back into
VR without a press, and a test build's log of each message between windows
(chromium 0017); a world back in VR when its sign-in window closes itself, kept
awake under that window, and Tabs over a world in VR (wolvic 0030); a test build's message log in the page
console (chromium 0018); each press logged with what it hit, and no window turn
on leaving VR (wolvic 0031); a frame's saved sign-in allowed after a restart
too (chromium 0019, wolvic 0032); the home page's door is its own setting, and
the engine and Airlock follow it, with no address of ours written in (chromium
0020, wolvic 0033); the door's worlds are one place for the microphone and
saved sign-ins (chromium 0022, wolvic 0034; [place.md](../docs/place.md)).
Test builds' native code at -O2, a build without the test log
(-PbitbrowserNoLog), and named test builds (-PbitbrowserBuildTag) (wolvic
0035).
The WebXR frame hand-off traced in Chromium (BitBrowser.XR.* slices), with an
immediate-copy switch that is off unless given (chromium 0021); each eye's
rectangle kept with the frame it belongs to, when a page scales its viewports
(chromium 0023, wolvic 0036). See [xr-frame-time.md](../docs/xr-frame-time.md)
and [gpu-check.md](../docs/gpu-check.md).
A passthrough-camera probe for test builds made with -PbitbrowserCameraSpike,
before the QR sign-in ([qr-scan.md](../docs/qr-scan.md)) (wolvic 0037).
A test build follows the laptop: its log and drop-page window go to the
address learned from the drop page it was downloaded from, or set in
Developer options, never only the one it was built with (wolvic 0038).
A test build updates itself from its laptop's drop page (/newest.json):
Install / Not now, then the headset's installer (wolvic 0039). Every other
dev build asks browser.bitblocks.network/updates/dev.json once a day, for this
repository's GitHub releases; Settings › Privacy turns it off (wolvic 0040).
The debug log, the drop window and the laptop are switched on at run time, in
Developer options › "Debug log to a laptop"; off for strangers
(wolvic 0041; 0042 gives the row room to type in). With it on, each world's
frame rate, load, memory and heat go in too (wolvic 0047, [docs/debug-log.md](../docs/debug-log.md)).
An update shows its download and says BitBrowser will close, then the new
version reopens itself (or offers a notification), and the debug log sends
its last lines before a crash ends the app (wolvic 0048, [docs/updates.md](../docs/updates.md)).
An update compares builds, not install times: each build carries its build
time (BuildConfig, and assets/bitbrowser-build.json, which the drop page gives
as built_ms), so reinstalling an older build no longer hides a newer one (wolvic 0049).
Only the focused window's page runs: a shown window that isn't focused keeps
its page hidden (no animation frames, slow timers, no media, no WebXR) until
you point at it, so a game beside you can't take a world's frames. A window
playing media with sound keeps running until its media stops (wolvic 0050).
Only a press on another window rests a window, never the pointer passing over
one; a window pressed in the last 5 s keeps running. When a world opens, the
window whose page opened it keeps running and the others rest, except one
playing sound (wolvic 0051).
The crossing stays in VR: the page between two worlds (an airlock) is shown
as the browser's panel in VR, not in the flat window; it can ask for that at
once with `nswp.showArrival()`; the give-up is 15 s; and no page flashes white
before it paints (chromium 0026, wolvic 0052, [docs/crossing.md](../docs/crossing.md)).
A resting window's sound plays on, but its page rests: a page playing sound is
hidden like any other (no animation frames, so a world beside you stops
drawing; slow timers), with its players neither paused nor muted, as a
background tab in Chrome. Only a playing video in view (no world open) keeps
its window fully running (wolvic 0053).
Headset clips: BitBrowser's picker lists the headset's recordings
(Oculus/VideoShots) with everything else, newest first, each video with its
length; and a drop page tab left at an old address of the laptop follows it to
the current one (wolvic 0054, [docs/headset-clips.md](../docs/headset-clips.md)).
`window.nswp.meter`, the NSWP kit meter's summary of each visit, goes to the
test log as a "perfmeter" line and to the drop page's perfmeter.jsonl; offered
only while the test log is on (chromium 0027, wolvic 0055, [docs/bridge.md](../docs/bridge.md)).
Signed in once, known in every world: the place file may name its sign-in site
(`"signin"`), and that site's frames (BitLogin's), and those of each site
allowed its saved data, have their own saved data in every https page with
nothing pressed; never in a private window; Settings' Forget forgets it
(chromium 0028, wolvic 0056, [docs/place.md](../docs/place.md)).
`window.nswp.scanCode()`: BitLogin's headset sign-in page asks the headset to
read the phone's QR code; only that page, at a press, one scan at a time, with
the room shown and Back to cancel (chromium 0029, wolvic 0057,
[docs/qr-scan.md](../docs/qr-scan.md)); ZXing's Java core reads the code
(wolvic 0061, Apache-2.0);
BitLogin's top-level `/connect/` page may ask too (chromium 0030, wolvic 0058).
Build E's camera probe also runs in a dev build with the test log on, once a
launch on the first world, only once the camera was allowed at a scan (wolvic
0059). The QR trial on the test runner: a debug build made with
`-PbitbrowserScanTest=<https origin>` lets that stand-in BitLogin scan, and a
picture in the app's files stands in for the camera; never in a dev or
release build (chromium 0031, wolvic 0060).
The test log keeps a world's visit when the app pauses, closes or crashes
mid-visit, and checkpoints it every minute marked "open" (the drop page keeps
each visit's newest record); an impossible app CPU or GPU time is no reading
(wolvic 0062).
A spike for foveation, multiview and layers: the GPU process logs once which
decoder and GL run and whether Qualcomm's foveation and OVR_multiview2 are
offered; each session's start logs whether "layers" is offered (chromium
0032); and the copy of a world's frame into the headset's eye buffers is
timed on the GPU, logged once a minute (wolvic 0063).
The copy's log also gives the frame and eye-buffer sizes, and once what the
headset's own GL offers for foveation and multiview; the copy samples with
highp coordinates (wolvic 0064).
The welcome offers "Sign in with your phone" (BitLogin's headset page) beside
"Not now", and Settings has a BitLogin section first: sign in, and your
BitLogin account (wolvic 0065).
BitLogin's own site is a sign-in site in every world from the start, so its
frame never asks Allow in BitBrowser (wolvic 0066).
Every `nswp.scanCode()` answers, even if starting or ending the scan fails
(wolvic 0067). The scan asks for the system camera as well as
the headset's, and Settings › BitLogin says plainly it can't see who is
signed in (wolvic 0069).
BitLogin's own top-level pages see `window.nswp.storageAccess ===
"granted-for-bitlogin"` while that holds (chromium 0033).
They also tell the browser who is signed in, `nswp.signedIn({npub, name,
picture} | null)`: a confirmation, a profile area in Settings › BitLogin, and
their round picture in the address bar, which opens a menu (chromium 0034,
wolvic 0070; only public fields are kept, and the picture is loaded with no
cookies, size-capped).
An Agents button opens BitPortal's Agents page as a window: the trusted
panel over a world, or beside the page in front. Hidden until that page is
live (wolvic 0068; BitBrowserAgents.PANEL_URL).
For our worlds (docs/plans/ecosystem-ux.md): Places on the home page, the
worlds entered in VR lately and those saved from Menu; a world that has the
microphone says so on arrival and in Menu, which can stop allowing it; the
world's name and load under the door while it loads; a frame-rate badge for
world makers in Developer options; and "Report this world", hidden until
BitPortal's report page is live (wolvic 0071).
A downloaded app keeps its own name (GitHub's redirect had made it ".bin")
and opens in the headset's installer from the downloads list (wolvic 0072).
Coming back to BitBrowser checks for a newer build again, at most every two
minutes; it used to ask once a launch, and the headset keeps it running for
hours (wolvic 0073).
Every update check reads the public feed and, when a laptop is set, the
laptop too, and offers the newer build; an unreachable laptop is skipped and
said so (wolvic 0074).
A QR scan that ends without a code says why on screen, with a short tag to
read out (no permission, no camera, camera error, no pictures, too dark, no
code); each scan asks the system for the camera again (wolvic 0075).
The frame-rate badge and one-line notices are drawn over a running world;
a private window's worlds stay out of Places; the phone's sign-in keeps the
same account's name and picture; the panel's address shows a port (wolvic
0076).
While BitLogin's pairing page is up, or a QR scan runs, the hand and
controller models hide (the pointer stays) and a head-locked window of live
passthrough, 28 by 21 degrees, 15 degrees below the eye line, is drawn over
every panel; Back closes it, and so does signing in. Without the runtime's
triangle-mesh extension the scan uses full passthrough as before (wolvic
0077).
"Report this world" in the Menu opens BitPortal's report page (wolvic 0078).
BitLogin's /device/ page, its new name for /headset/, may scan too (wolvic
0079; the engine's half is chromium 0035, in a later build).
The engine lets /device/ scan too (chromium 0035). Turning off a world's
microphone in the VR Menu stops its open microphone at once, without leaving
VR, and Forget answers also drops what the engine remembered this run, frame
storage permissions included (chromium 0036, wolvic 0080). BitLogin's scan
page can stop its own scan with `nswp.cancelScan()` (chromium 0036).
A page's file chooser (Send screenshots on the drop page, an upload button)
goes to the tab in front: the engine's chooser hook was one global, taken by
whichever tab was made last, so the picker could go to another tab and never
show. Each way the chooser ends is now logged, and a failure cancels it
instead of leaving it pending (wolvic 0081).
Holding grip and pointing moves the room window, within 30 degrees either
side and 40 below to 10 above the eye line; it opens where it was left, and
the first two times it says how (wolvic 0082).
The Agents button opens BitPortal's live Agents page (wolvic 0083).
A door can carry a card, the kit's third argument to `nswp.navigate`: the
engine passes it on for a door that can be opened, at most 16 KiB, dropping
only its announcement if it's larger (chromium 0037). The Airlock shows its
title and summary as plain text, "As <host> describes it", and its picture
only once fetched (while the Airlock shows, no cookies) and matched to its
sha256. The card's world announcement counts only when NSWP-01's four
"Verified" rules hold against the destination's own manifest; then it reads
"As <host> describes itself", with no badge for any key, and a changed key
is told. The signature check only verifies: no key is held and nothing is
signed (wolvic 0084).
The Airlock's share box remembers each site: a choice the visitor changed
and continued with is carried by later doors to that site, straight
through, outside private windows and under the default sharing setting;
Forget answers clears it. The door card moved into the Airlock's body, as
in 0084 it hid or was overwritten by the share box's explanation (wolvic
0085).
The Airlock warns of a world BitPortal's operators have blocked, or whose
maker they have: their signed lists are read from a static file BitPortal
publishes (never from relays), each checked against the pinned operator
key. A world is matched as BitPortal's Airlock does: by its own signed
announcement carried in the file (the origin its url names), and through
its own site's manifest. A blocked world never goes straight through;
Go back and Go anyway; no door waits for the read (wolvic 0086).
A door to the page's own site (same https origin) always goes straight
through, with no Airlock, card, share box or block warning, even with Ask
at doors on and on the first door: nothing new is entered (wolvic 0087).
List entries are read exactly as BitPortal reads them: a kind with leading
zeros is the same number, and a name with control characters or over 512
bytes is dropped, so the two never disagree about a world (wolvic 0088).
Settings › BitLogin › Agents tab, off by default: on, BitPortal's Agents
page is a tab of its own, in a window beside the one in front, and opens
again each time BitBrowser starts, where it was left; only one, never over a
world or in private windows. The headset log says once whether the headset
has speech recognition and text-to-speech, and the Agents page's title as it
changes (wolvic 0089).
One Agents client: the Agents button and the VR menu's Agents (left Menu,
in any world) open the page where the Agents tab or panel was last left,
and closing the panel over a world keeps its place (wolvic 0090).
The page that adds a computer to Agents (BitPortal's /agents/add, a
one-time code in its address) is never kept (wolvic 0091).

**Backed out for now (2026-12-15).** The owner's headset has shown no browser
window on every build since 2026-12-14 (the bar draws; the window's first
frame never comes). Until each is cleared on its own with his log on, these
are backed out by later patches, so the stack still applies in order:
chromium 0021 and 0023 (by chromium 0024 and 0025), wolvic 0036 (by 0043)
and 0035's -O2 (by 0044). Wolvic 0045 turns off Android's backup and gives a
fresh install Wolvic's developer defaults once.

Chromium 0038 and Wolvic 0092 pair the native interstitial with fresh
stereo texture acquisition during carried navigation. See
[the handoff and host checks](../docs/carry-frames.md).

**The engine set after the picker build** (chromium 0040-0043, wolvic 0117, 0118, 0120, 0121; wolvic 0116 goes
before them):
- Compiled JavaScript and WebAssembly are kept between visits, 64 MB each at most, never for private windows; Clear
  empties them. Developer options › "Keep compiled code between visits" turns it off, to compare (chromium 0040,
  wolvic 0117).
- The debug log gets a door's press to first drawn frame, each process's memory, the GPU's name, and how a world is
  drawn as it enters VR: route, size and samples. A GPU or CPU time over a second is no reading (chromium 0041, 0042,
  wolvic 0118). `sh tests/door/test.sh <patched wolvic>` checks the door timer.
- Display settings' anti-aliasing choice, which nothing read, sets the samples of worlds in VR: 4x by default, and
  only where the GPU resolves them in its tile memory (chromium 0042, wolvic 0121).
- "Cookies & Site Data", which did nothing, works after a warning; Menu › Browser clears the open site alone
  (chromium 0043, wolvic 0120).

**Graphics time for our own speed tests** (chromium 0044, wolvic 0122): `nswp.gpuTime(seconds)`, only on the
addresses listed in the engine. See [docs/gpu-time.md](../docs/gpu-time.md).

**The loading door and staying in VR** (chromium 0045, wolvic 0123): the door says where you're going, Go back and
Leave VR work there, and the 15 seconds start when the page has loaded. See [docs/crossing.md](../docs/crossing.md).

**Starting VR** (chromium 0046, wolvic 0124): pages are told the main pointer is touch, because a controller's press
arrives as one; told it was a mouse, a world laid itself out for a desk and turned the view with the hand. If a page
is allowed to start VR and isn't in it six seconds later, or VR ends before anything was drawn, the browser says so.
It can't speak for a page that never asked.

**A page's question over the Agents menu** (wolvic 0125, 0126): it opens in front of the menu, not behind it on the
window; closed without a press, it is a no for this time; the menu or panel under it comes back. **Last crash**, in
About & help, reads Android's own record of why BitBrowser, a page or the graphics part stopped, and when it was last
closed by hand (wolvic 0127). Shown there only; nothing is sent. The keyboard's listening box opens in
front of Agents too, and Last crash keeps the microphone's latest steps (wolvic 0128).
The box says how much of the speech model it has fetched, and when it's getting ready. In a message it types each
piece as it's said and stays open through pauses, until 3 seconds after the last word; a search or an address ends at
the first pause. With no words for 8 seconds it says so, with "Try again", then closes (wolvic 0129).

**The VR button** (chromium 0047, wolvic 0130, 0132): `navigator.xr.offerSession`, and a button on the address bar while
an offer stands. The message about a slow start goes with its page, and Settings lists the last VR steps. See
[docs/vr-button.md](../docs/vr-button.md).

**How hard the headset is working** (chromium 0048, wolvic 0131): `nswp.load`, only on our own addresses listed in the
engine, with the time each step of a frame takes. See [docs/headset-load.md](../docs/headset-load.md).

**The VR shell at -O2 in test builds** (wolvic 0133): it was at -O0. Asserts stay.

**Hands and controllers at the head's moment** (wolvic 0134): in a world they were placed one refresh earlier than the
head. If the headset has no position that far ahead, a hand is placed as before, and stays so until 10 good frames in
a row. Test: `tests/hands`.

**Overlapped frames** (chromium 0049, wolvic 0135, [docs/overlap-frames.md](../docs/overlap-frames.md)): a world may
start its next frame before the last one is shown. A switch in Developer Options, off by default.

**A window over a world** (wolvic 0179): as wide as our menu, with Close in its bar. BitLogin's stays while a payment
is on its way. See [docs/trusted-panel.md](../docs/trusted-panel.md).

**Never black beside a world** (wolvic 0181): with one of our panels over a world, the soft copy behind its held picture
goes over into one calm colour from the picture's edge, and that colour fills the rest of the view. Not where the room
shows through. If the headset's own window ends a world, the sky or the room follows at once.

**What was held as a window opened** (wolvic 0184) has to be let go before it counts there (`HeldPress.h`; `tests/hold`).

**The test of files saved from a page** (wolvic 0185) runs as Android 9, as the others do; the app does the same as before (`SavedByPages.java`).

0186: closing BitBrowser closes its tabs, and it starts with Cyberspace in front and BitAgents beside it (switches: Privacy, and BitAgents at startup). Not built and not run on a headset yet.

**A file from the headset's own window** (wolvic 0182) reaches the page: the menu under the picker stays meanwhile. Over a
world the picker opens no window of the headset's, and its question about pictures comes by a press, in the room. A
picker that goes away unanswered tells the page that nothing was chosen.

**Behind the headset's own picker** (wolvic 0180): the sky or the room goes on following the head while the app is
paused, if the headset still asks for pictures then. Only a headset can tell. Not when the picker is opened from
inside a world, which stands as it did.

WebXR Layers stay hidden from pages while the headset device doesn't offer
them (wolvic 0116). three.js picks its frame path by whether
`XRWebGLBinding.createProjectionLayer` exists; hidden, it uses XRWebGLLayer
and the engine's own multisampling. Developer options, 'Faster drawing in VR
worlds', turns this off after a restart, to compare the two. 0115 is a separate change (the prompts).

Prompts (alerts, confirms, text, sign-in, choice, saved logins), the shared
dialog that the Airlock and questions in VR use, and the address bar over a
trusted panel follow [docs/design.md](../docs/design.md) (wolvic 0115). The
Airlock says what goes with you as its box is ticked, panels in VR fit what they
say, and the Agents bar says what Dictate will do.

**Calls to the headset that fail** (wolvic 0187): one is a picture left out. A second without any closes the
world, and "VR closed" says so; the app goes on. If the headset takes its session back, the app closes in
good order. Tried without a headset in `tests/hold`.

The end of a round and a film's sphere are under the same guard (0188).
Only failures while the headset asks for pictures count: never with it off or asleep, or its own menu open (0189).
A page's file box is always answered when the menu closes, and one that can't be opened leaves a line saying why (0190).
While a window of ours is open over a world, a held world, the loading view and rounds without a picture are
counted, with whose ray was on the window; one line beside Last crash, only when something went wrong (0191).
While a world loads behind one of our windows there are stars, not black, and the loading card is drawn over
the stars instead of as a layer under them; a question that was answered is never dismissed again (0192). A pause is not counted as a held world (0193).

**A page's question always gets an answer** (wolvic 0239): a window that closed in its first second kept the
place where all pages' permission questions arrive, and the next question stopped the app. The place now
goes back to the page behind it, and no answer counts as no answer.

**BitBrowser's own reports** (wolvic 0240-0250): why it last stopped, and how long pages take to load,
go to BitBlocks by themselves, after a notice and with one switch in Settings, Privacy (on at first in
Dev builds). No page address, name or time of day. The engine here can't time a world for them, so
that part is off. After two early stops nothing is measured.
The report on a stop keeps the places where it began, not only those that noticed (0248), the kind of
fault by its class name, never its message, whether it was in VR, and which of our own worlds was open (0249).
Whatever goes wrong in a report ends there and never stops the app; the notice counts only while BitBrowser
is in front, and nothing from before it is sent (0249).
In a private window and on sign-in and payment pages neither the world nor VR is said (0250).
In this line several menu pages may be kept; keptPage says it for all of them (0246).

**Go back past the look-up** (wolvic 0252): a door that names only a Nostr address goes through the
portal's /go/, which finds the world. The world now takes that page's place in the tab's history, so Go back
leads to the world before, not into the same one again. /go/ is no longer kept among the recent worlds.

**Small mends after the reports** (wolvic 0253-0255): Last crash keeps the last five faults in the app's code
instead of one; a page that asks for the microphone, the camera or an Android permission after its window has
gone hears no instead of nothing; the note on reports counts as seen after 8 seconds in one go, waits for the
next start when it was taken away before, and says that a stop's report has the kind of fault and whether VR was on.

**The headset's name** (wolvic 0256): the user agent ends in "(Quest 3S)", "(Quest 3)", "(Quest Pro)" or
"(Quest 2)"; any other model isn't named. The desktop version of a site is asked for without it, as before.
"Desktop site" (0257) asks for the desktop version from its first request on, not only after a reload.

**Softer edges in worlds** (chromium 0056, 0057, 0062, angle 0001, wolvic 0251), for a build of its own: fixed foveation.
Off at first, then medium or strong. The row is in the menu over a world and in Settings, Display & comfort; a running world
follows from its next picture. It is the most a world gets: a page can ask for less with `XRWebGLLayer.fixedFoveation`,
never for more. Our own speed tests' pages can set it for the length of a test. The sharp spot of each eye lies where that eye looks straight ahead, from the view the headset gives for
it. No strength is coarser than a floor of its own.
A driver may hold the setting and still draw everything, so `nswp.gpuTime` tells several things
([docs/gpu-time.md](../docs/gpu-time.md)): only a test picture and the graphics time together say that it works. Point sizes and
lines made from neighbouring pixels aren't corrected at the edge. A world on a projection layer isn't touched.
The numbers 0052 to 0055 and 0058 to 0061 belong to other lines.
**angle 0001** is for ANGLE, a repository of its own inside Chromium's ([RECIPE](../build/RECIPE.md)).

**The file list stays where it was scrolled to** (wolvic 0258): it went back to the top after about one row,
each time a small picture arrived. And a window whose place or size is no number is left out of a round instead
of the headset refusing all of it; the line about a box beside Last crash counts rounds the headset refused.

**The line about a box says more** (wolvic 0259): how often a hand pointed past an open box, and how often a
window came in front of one that belongs before it, or the sky or the hands went missing from the picture.

**The windows are sorted by a real order** (wolvic 0260): what lies in front is worked out for each window
before the sorting, so three windows can't each come before the next. `tests/order/test.sh`.

**The pointer's dot is seen on our own panels** (wolvic 0261): on the menu, Agents and other panels painted into
the eyes' picture, in the room and over a world. Until now the dot lay under them.

**The hands have their place before any window** (wolvic 0262): a headset draws 16 layers in one round. With three
windows, the keyboard and a box open there were 17, and the eyes' picture, with the hands in it, was the one left
out. Now it and the dots come first, and a window's small bar is left out if need be. `tests/order/test.sh`.

**A bar that isn't drawn can't be pressed** (wolvic 0263): when there is no room for a window's bar, no hand hits
it, and a tooltip gives way before any bar does. `tests/order/test.sh`.

**Reports go one every four seconds** (wolvic 0264), not all that wait at once; when the collector has too many,
the rest waits for the next start. What is reported stays the same.

**More is counted while a box is open** (wolvic 0265): a window gone from one round to the next, the eyes' picture
covering what is behind it, the headset having something of its own in front, and which of these came within a
second of a ray going past the box. Only counted, on the headset; nothing behaves differently. "Last crash" says
which build a kept crash came from, and a permission question without an answer leaves its kind in the log.

**Our menu is a layer in the room** (wolvic 0266): the menu, the BitAgents page on it, its keyboard, its file list, the
bar with Copy and Paste and the short line are as sharp as a page, if the headset has room for one more layer. Both
hands' dots and a tooltip keep their places first. Without room they are painted as before. Over a world nothing changes.
The answer stands for as long as the panel is up, and a box that is closed gives its place back (wolvic 0267).

**Where a window goes on a forearm** (wolvic 0268): the sums for a window that stands on a raised arm over a world, and
for when an arm counts as raised. They are those of BitPortal's menu on the arm, and `tests/arm/test.sh` holds that menu's
own twelve written cases against them. Nothing uses them yet, so nothing looks or behaves differently.

**A panel over a world can go out of sight without being closed** (wolvic 0269): the page behind it stays as it is, with
what is written in it, and the world has its view and its buttons back from the same picture on. The Menu button brings
it back. Nothing sends a panel out of sight yet. `tests/arm/test.sh`.

**Beside a window on the arm, each hand is the window's or the world's** (wolvic 0270): it is decided as a button goes down
or a stick is pushed, by where the hand points, and holds until it is let go. The hand that carries the window keeps its
stick in the world and is untracked there meanwhile; when it takes hold of something, the window goes and the world hears
the grip. A panel with a question in it can't go out of sight, and one closed out of sight leaves nothing hidden. No window
stands on an arm yet. `tests/arm/test.sh`.

**A window opened from the menu on an arm stands on the other arm** (wolvic 0271): BitAgents, Files, Wallet and Account.
Raised, it is there; lowered, it is out of sight and the world has everything back. It stands still under a press, a second
at most. It stands before the eyes while something in it has to be answered, and if the arm isn't up or holds something as it
is asked for. In each picture the arm comes first, then the window's place, then the hands against that place, then the
drawing. A window, beam or dot whose place isn't a number is never drawn. `tests/arm/test.sh`.

**Beside a window on an arm, a bare hand stays in the world's list** (wolvic 0272), without a place, as a controller does.
A window asked for while its hand is busy stays before the eyes until it is asked onto the arm. `tests/arm/test.sh`.

**The keys of a window on an arm stand in its lower part** (wolvic 0273). The page above them gives way in one step and
keeps its width. A letter is 2.5 x 2.4 cm, which is 3.1 degrees at 45 cm and 2.6 at 55; Zhuyin, with 13 keys in a row, has
2.7 and 2.2. The key under the ray as the trigger was pulled is the one typed, however the hands shake. What was up as the
arm went down is up again as it is raised. Before the eyes it is the keyboard as ever, and the bar's button leads there and
back. `tests/arm` measures every language's keys; `KeysOnArmTest` presses them.

**A dot in the bar when the page says something is new** (wolvic 0274): a title that begins with "(2) ", as tabs do it.
Out of sight nothing else happens. The page takes the number away once it has been seen.

**A window on the arm, second round (0275-0279).** 0275: sent off an arm that stays up, it comes back only with a new raising; what has to be answered ends with its window and with the session; a squeeze gives the hand back only if the window went. 0276: the hand that types on it is given to the world turned about its own ray, by the least angle that doesn't look like a raised arm, never while it holds something down that is the world's (`WristTurn.h`). 0277: a squeeze that ended before the world was told isn't handed on. 0278: over a world that gives no picture for a second a window of ours stands among the stars, or in the real room of a see-through session, and its bar says so and has "Leave VR"; the world is back with three pictures within half a second (`WorldHangs.h`). 0279: accents and languages are dark on the arm, and the bar shows the address after a press on the name, always for a page of BitLogin's. Tests: `tests/arm`, `KeysOnArmTest`. Not tried on a headset.

**A window on the arm, third round (0280-0285).** Six things found in reading. 0280: a window that is removed keeps no hand, no place in front and no arm; another one in front stays. 0281: the squeeze that sends the window away and the next one are two for the world. 0282: Files and Wallet always say they are pages of BitLogin's. 0283: a press ends where it began, so a letter at the keyboard's edge isn't lost when the ray slips over the page. 0284: leaving a world waits 0.3 seconds for the engine; one that has stopped is overruled, and what it says late about the old session counts no more; a session begun meanwhile is told from it (`VrHold.h`, `VrEndWatch.h`). 0285: as a world begins, the render thread no longer waits for the app to stop its windows (`VrTurn.h`); put aside by the headset at that moment, both waited for each other for good. 0285 needs none of the others and applies from 0261 on. Tests: `tests/arm`, `tests/hold`, `tests/entry`, `KeysOnArmTest`, and `tests/vr-state`, which runs the app's own `ExternalVR.cpp` against a made-up engine. Not tried on a headset.

**Licences.** These patches change other projects' files, and the changes
take those files' licences, not this repository's MIT: BSD-3-Clause for
Chromium and Wolvic's Chromium, MPL-2.0 for Wolvic. Nothing of Meta's SDK is
in them.

**Not yet run on a device.**
