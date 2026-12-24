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

**No wolvic 0133.** It compiled the VR shell at -O2 in test builds. 2026-12-22-hands, the first build with it, crashed at
the start on a Quest; the same build without it opened. See
[docs/native-compile-settings.md](../docs/native-compile-settings.md).

**Hands and controllers at the head's moment** (wolvic 0134): in a world they were placed one refresh earlier than the
head. If the headset has no position that far ahead, a hand is placed as before, and stays so until 10 good frames in
a row. Test: `tests/hands`.

**Overlapped frames** (chromium 0049, wolvic 0135, [docs/overlap-frames.md](../docs/overlap-frames.md)): a world may
start its next frame before the last one is shown. A switch in Developer Options, off by default.

**Windows that fit your room** (wolvic 0148): Menu, Settings, Quick settings, Room layout; while passthrough is on, Fit room in the dock too, with
Put back beside it (wolvic 0158). If BitBrowser stops with it on, it is off at the next start and a line says so; the
places stay kept (wolvic 0160). Off at first; until it was on once since the start none of its native code runs, and every window is
laid out as before. On, each window stands at its own place and size in the headset's room space and is found there
again. The sums are in `RoomLayout.h`, checked by `tests/room/test.sh <wolvic>`. See
[docs/plans/room-layout.md](../docs/plans/room-layout.md). Not tried on a Quest.

**Agents stays where you left it** (wolvic 0147): closing the menu keeps the Agents page, hidden, for up to 30 minutes
instead of destroying it, so it opens at the same thread, with the draft, and catches up. It is closed when memory is
short, private browsing begins, site data is cleared or BitBrowser closes. Selected text has Copy, Cut, Paste and
Select all. Not tried on a Quest.

**No black beside a world while attaching or dictating** (wolvic 0146, [docs/boxes-over-a-world.md](../docs/boxes-over-a-world.md)):
a soft, wide copy lies behind a world's picture while one of our panels is open, the boxes' heavy work gives way, and
Last crash has a line for each of the latest boxes. Not tried on a Quest.

**Why it last stopped** (wolvic 0140, [docs/last-exit.md](../docs/last-exit.md)): one report goes by
itself at the next start, once the visitor was told, with a switch in Settings, Privacy.

**What is shared** (wolvic 0149): Settings, Privacy says exactly what they hold, who gets them and
how to turn them off, and the first start's notice opens it. Wolvic's privacy policy says in one line that it doesn't cover
them. Under Do Not Track, "See what sites are told" opens our page that shows whether they are. Not tried on a Quest.

**Ten minutes apart, after a restart too** (wolvic 0150): how many minutes and pages were measured today, and when the next
minute may begin, are kept in one place that a restart doesn't clear. Each limit the page names has a test.

**The reports are on** (wolvic 0151), and a world's speed report ends with `keptPage`: whether Agents was left open beside
it. The log says it as a world begins, and What is shared names it. Not tried on a Quest.

**After two early stops, a plain start** (wolvic 0152): a mark (`start-mark.txt`) is written before anything else and
goes once BitBrowser has been in front for 35 seconds, or is put away. Two starts of a build in a row that left it, and
the next opens without last time's tabs, Room layout or measuring. A line says so; a press on it puts the tabs in the
tab list, none of them loading. Else they stay in their file. A plain start that lasted is followed by a usual one. The report of an early stop goes at once, before the engine and the tabs.
Not tried on a headset.

**A kept tab file that lacks parts** (wolvic 0153) no longer stops the start: windows without a place and tabs that
couldn't be read are left out. `OldDataTest` reads what earlier builds keep on the headset, whole and damaged
([release-safety.md](../docs/release-safety.md)).

**The shared memory has a version and size that are compared** (chromium 0055, wolvic 0154, always together,
[docs/release-safety.md](../docs/release-safety.md)): where the app and the engine lay it out differently, pages are told
that there is no VR, nothing is read or written, and Last crash says why. Not tried on a headset.

**The window to the room only for a scan or a code** (wolvic 0157): it no longer opens on BitLogin's account, wallet and
files pages. Not tried on a headset.

**BitAgents over any world, one press away** (wolvic 0156; the name on every screen is wolvic 0155): if it was the last
thing open in the menu and its page is still kept (30 minutes), the left Menu button opens it directly, with thread and
draft. "BitBrowser" in its bar leads to World controls; Resume and Leave VR stand in the bar itself. The first time it is Menu, then BitAgents. A world's button may open its
address ([docs/bridge.md](../docs/bridge.md)). Not tried on a headset.

**Nothing fetched from Igalia, heyVR or Mozilla at a start** (wolvic 0141). Wolvic asked for four files and the visitor's
country every time it opened. The list of 44 surroundings and 12 keyboard dictionaries is now in the app
(`res/raw/remote_props.json`). Their pictures and files still come from igalia.github.io: a surrounding when it is picked,
the small pictures when Settings › Environment opens, a dictionary when its keyboard is first used, English included. The
country set only which search engines are listed; the headset's language and region do that now, as they did when Mozilla
gave no answer. Test: `BundledPropertiesTest`.

**How worlds run and pages load** (chromium 0053, wolvic 0142, [docs/speed-reports.md](../docs/speed-reports.md)): a
minute of a world in VR at most every ten, and each page's loading times, under the same switch. Off like the last stop.

**Do Not Track** (chromium 0054, wolvic 0143): a switch in Settings, Privacy, off at first. On, sites get `DNT: 1` and
pages can read it, and BitBrowser's own reports stop. Open pages learn of a change with their next request, workers when
they next start. Sites may ignore it, and the row says so.

**Files and Wallet inside the menu** (wolvic 0159, [docs/native-menu.md](../docs/native-menu.md)): BitLogin's own pages in
the place BitAgents has, from one list of panels. A page is asked before it is closed, and one that is paying stays.
Links to other sites open in a tab behind the panel, downloads ask in front of it, and Wallet waits for its payment test
(wolvic 0161).
Tests: `KeptPanelsTest`, `BitMenuStateTest`.

**Windows side by side** (wolvic 0162): a new window takes the size of the one in use, and "Same size" in the menu evens out
windows that differ. Nothing changes a window's size by itself.
Test: `WindowSizesTest` (wolvic 0164).

**Room layout: the stick sets distance and size** (wolvic 0163): while a window is held by its bar, forward and back move it
away and nearer, right and left make it larger and smaller. Only the way the stick leans further counts. Test: `tests/room`.

**The line under the dock sets distance and size** (wolvic 0165), in the usual layout: while it is held, the stick does for all windows
together what it does for one in Room layout, their bars and the dock included. From 1.2 to 8 m and from 0.2 to 2.8 times the usual size,
as far as the side windows stay ahead: at the usual 4.2 m up to 1.5 times. Nearer than their size allows
they become smaller too. Kept until the next start; Put back, in the dock once something was moved, brings the usual layout. Until the
line is used no line of it touches the drawing. Tests: `tests/room`, `WindowsTogetherTest`.
The curve they stand on follows the distance (wolvic 0166): by calculation a side window looks at most 3% larger than the front one at 8 m, and
up to 10% smaller at the nearest. Keyboard, menu and questions stand well before the windows and are placed from the eyes (wolvic 0167):
as large as ever, however large the windows. Test: `tests/room/ApartTest.cpp`.
The dock hangs under its window and is seen between 1 and 1.3 times its usual size (wolvic 0168), so that the line can always be caught again.

**A page's sound becomes words** (wolvic 0169), on the headset: the page holds the microphone, hands its sound over a message port and gets
only words back. The English speech model comes with the app. Not built yet. See [docs/speech.md](../docs/speech.md). Test: `PageWordsTest`.

**A whole folder at once** (wolvic 0170), where a page takes several files: picked in the headset's own picker, then shown in our list by name,
all ticked, and Choose says how many. With its subfolders, without hidden files, 500 at most. The page gets the files without their paths.
Test: `FileGalleryTest`.

**Files saved from a page** (wolvic 0171) are in the picker's list too. They lie in Android's Downloads but not in its download history, which
was all the picker read besides pictures and videos. Only BitBrowser's own files are asked for, so no permission is needed.

**Last crash: before or after it had opened** (wolvic 0144): a note Android keeps beside its record of the stop, with the
build. With wolvic 0145 the report says it too (`opened`). See [docs/last-exit.md](../docs/last-exit.md).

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

**Licences.** These patches change other projects' files, and the changes
take those files' licences, not this repository's MIT: BSD-3-Clause for
Chromium and Wolvic's Chromium, MPL-2.0 for Wolvic. Nothing of Meta's SDK is
in them.

**Not yet run on a device.**
