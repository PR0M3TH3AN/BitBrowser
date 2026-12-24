# BitBrowser TODO

One line per thing to do. `[x]` is done. **On hold** says what it waits for.
Why each one matters, and what the code says, is in [seamless.md](seamless.md)
(items 1 to 7) and [roadmap.md](roadmap.md). Rewritten 2026-12-08 at the
BitPortal Orchestrator's request, so the owner's backlog page can show each
item. Nothing below has been confirmed on a headset unless it says so.

Update the relevant Agents task in the PR that completes it. Add the Dev
version when it ships and keep headset checks open until someone records
the device, version and result. Track website work in
[BitPortal’s Agents in VR checklist](https://github.com/PR0M3TH3AN/bitportal/blob/main/docs/TODO.md#agents-in-vr).

The line still holds ([meta-terms-checklist.md](meta-terms-checklist.md)):
every item is generic browser work. The browser never holds a key, never draws
a payment, never learns what BitLogin is.

## 0. Starting VR

- [ ] **VR from the flat page, on the headset.** 2026-12-21: pressing VR in a world left the owner on the flat page with the view following the controller. Seen on a laptop when the page is told the main pointer is a mouse; chromium 0046 says touch. Whether BitBrowser said mouse on the Quest was not measured.
- [ ] **A VR button on the address bar,** there when the page offers VR ([vr-button.md](vr-button.md)). Built 2026-12-21 (chromium 0047, wolvic 0130); not tried on a headset.
- [ ] **What the headset is doing, for our own speed tests** ([headset-load.md](headset-load.md)). Built 2026-12-21 (chromium 0048, wolvic 0131); not tried on a headset.
- [x] **The message that VR didn't start goes with its page,** and Menu lists the last VR steps (wolvic 0132).
- [ ] **A start that hangs can be tried again without restarting BitBrowser.** Wolvic 0124 says it didn't start; the engine still holds the first request.
- [ ] **A voice message in Agents, on the headset.** 2026-12-21: BitBrowser froze and the screen went black when the owner left one. From the code, two boxes opened behind the Agents menu, dimmed the surroundings and took every press: the page's microphone question (wolvic 0125) and the keyboard's own listening box, which needs no question (wolvic 0128). It was the keyboard's (the owner, 2026-12-22); Last crash keeps the microphone's steps. The box also closes by itself now when nothing is heard (wolvic 0129).
- [ ] **Speak in a world: the page's sound becomes words on the headset** ([speech.md](speech.md)). Written 2026-12-23 (wolvic 0169), not built or tried. In a build of its own after Room layout's. To see on a Quest: the first words after a press, whether the world stutters. A better model is to be compared first with today's.
- [ ] **A whole folder for a page** (asked 2026-12-23). Written without paths (wolvic 0170), not built or tried; to see on a Quest: whether its picker opens folders at all. With paths (`webkitdirectory`) it needs the engine, whose file chooser knows no folder mode: in the next engine set.
- [ ] **Files saved from a page can be chosen again.** Found in the code 2026-12-24: the picker read Android's download history, pictures and videos, and a file a page made isn't in that history. Written (wolvic 0171), not built or tried; to see on a Quest: save a sound from a page, then find it under Attachments.
- [ ] **No black beside a world while attaching or dictating** ([boxes-over-a-world.md](boxes-over-a-world.md)). Built 2026-12-22 (wolvic 0146), not tried on a headset. If it was in the flat room, the cause is another: read the line in Last crash.
- [ ] **A panel over a world that keeps moving when the world is late.** It is drawn into the world's picture, so it stands still with it. It would need a layer of its own.
- [ ] **Send why BitBrowser last stopped** ([last-exit.md](last-exit.md)). Built 2026-12-22 (wolvic 0140), off; not tried on a headset.
- [ ] **Tell BitBlocks how worlds run and pages load** ([speed-reports.md](speed-reports.md)). Built 2026-12-22 (chromium 0053, wolvic 0142), off; not tried on a headset.
- [ ] **Last crash says whether BitBrowser had opened** (wolvic 0144, 2026-12-22). Not tried on a Quest. To check: a build made only for this that stops on purpose, once before its first window and once after; never on the update feed.
- [ ] **A plain start after two early stops** ([release-safety.md](release-safety.md)). Built 2026-12-23 (wolvic 0152), not tried on a headset.
- [ ] **A plain start keeps the tabs opened in it.** They are saved only once the note is pressed, so an hour's work without a press is lost at the next start. Keep both, last time's tabs and the new ones (the Orchestrator, 2026-12-23).
- [ ] **No tick in front of "BitBrowser stopped twice".** It looks as if something had gone well. Another sign, or none (the Orchestrator, 2026-12-23).
- [ ] **A start check before each release,** and **BitBrowser Preview** ([release-safety.md](release-safety.md)).
- [ ] **Do Not Track in Settings, Privacy.** Built 2026-12-22 (chromium 0054, wolvic 0143), not tried on a Quest. Sites get `DNT: 1` and pages can read `navigator.doNotTrack`; BitBrowser's own reports stop. To check on the built browser: a page of ours that shows the `DNT` its request had and `navigator.doNotTrack`, with the switch off, on and off again; a page that was already open; and that a waiting report is gone once it is on. Not done: Global Privacy Control (`Sec-GPC`), which the engine doesn't have and which has legal weight in some places, so it is a question of its own.
- [ ] **Rows that switch at once shouldn't have an arrow.** In BitBrowser's menu every row ends in an arrow, also those that only turn something on or off (Do Not Track, Share speed and crash reports, Bottom dock, Tab position, Passthrough, Start in passthrough, Check automatically). An arrow promises a page. Give all of them a switch or no arrow, in one go (the Orchestrator, 2026-12-22).

## 1. A trusted panel over the world

- [x] **Milestone 1: a page-opened window as a panel over a running world.** Built 2026-11-25; hands drawn over it, input to the panel, closes on `window.close()` or Menu ([trusted-panel.md](trusted-panel.md)).
- [ ] **Try milestone 1 on the headset.** First question: is the text readable when drawn into the VR frame.
- [ ] **Address and lock drawn by the browser above the panel.** From the window's real origin.
- [ ] **The visitor's secret.** A picture or word chosen once, shown only on the browser's own layer.
- [ ] **Hold left Menu for the browser's own layer.** A short press stays Back; how long a hold is for the headset to say.
- [x] **Never take a button a world uses.** Checked 2026-12-08: in a session the browser watches only the left Menu (☰); A, B, X, Y, triggers, squeeze and sticks all go to the world, as the kit's map needs (BitPortal Orchestrator, 2026-12-09).
- [ ] **Your own pages in VR.** Settings done 2026-12-09 (wolvic 0020, from Where to?); history and downloads still open flat. Settings, history, downloads and the prompts open as panels during a session, never by dropping to flat; the owner's rule, stay in the 3D world (BitPortal Orchestrator, 2026-12-09).
- [x] **The same hands.** 2026-12-09, wolvic 0020: the kit's hand at rest, baked by `tools/bake-hands.py` (solid: Wolvic's model reader has no transparency; fingers don't move). Over the panel, prompts and the Airlock, draw the kit's hand models and the owner's pose (NSWP packages/sdk/assets/hands, MIT) (BitPortal Orchestrator, 2026-12-09).
- [x] **An Agents tab.** 2026-12-16, wolvic 0089: Settings › BitLogin › Agents tab, off by default. On, BitPortal's Agents page is a tab of its own beside the window in front, and opens again at each start where it was left (the owner's ask, NSWP backlog agents-panel-in-bitbrowser).
- [x] **Agents from every world.** Left Menu › Agents opens over a world (Wolvic 0090). The separate startup tab is optional.
- [ ] **BitAgents one press away in any world.** The owner, 2026-12-23: "why the heck is bitagents required to only work in my home room?!" It opened over any world already, two presses into the left Menu button, and nothing says so there. Built (wolvic 0156): Menu goes back to it directly for 30 minutes. A world's own button opens the full panel. Not tried on a headset. Still open: how many wait for an answer, on the button; the page's title will say it.
- [ ] **A window opened from a page panel over a world is never shown** (found in the code, 2026-12-23): a sign-in from it, for example. The BitAgents address no longer meets it from wolvic 0156; other pages do. The keyboard's microphone box isn't drawn there either, unless the panel is the wide one.
- [ ] **A line over a running world that takes no controllers** ("Menu on your left controller opens BitAgents and BitBrowser.", once). Not small: everything the browser draws over a world today takes the controllers from it while it's up. Needs its own drawing in the native part.
- [ ] **Starting check, once there is one:** open BitAgents over a world, write a draft, close it, open it again: the draft is still there.
- [x] **Share the full Agents workspace with BitPortal.** Dev [2026-12-21-agents](https://github.com/PR0M3TH3AN/BitBrowser/releases/tag/dev-2026-12-21-agents) shipped the dedicated menu surface (Wolvic 0112–0113, source `d33ae13`). The dock opens the workspace without creating a browser tab. Quick chat remains available. [BitPortal #610](https://github.com/PR0M3TH3AN/bitportal/pull/610) aligned the website and panel styles.
- [ ] **Agents keeps up.** The owner, 2026-12-23: threads don't sync and features are missing. Closing the menu destroyed the page, so each opening signed in and asked every computer anew. Built (wolvic 0147): the page is kept for 30 minutes, and selected text can be copied. Not tried on a headset. Still open, with BitAgents: a first opening shows nothing until a computer answers.
- [ ] **Agents in the background costs a world nothing.** Hidden, it draws nothing and its timers are held back, but a message arriving still runs. Wolvic 0151 says in the speed report whether it was open. Still to do: close it as a world begins when memory is short, once its page saves unsent words by itself; and with the next engine build, freeze it while a world is in VR and thaw it when the menu opens (`WebContents::SetPageFrozen`).
- [ ] **Agents, on the headset.** Check controller focus, project selection, keyboard, dictation, read-aloud support, downloads and reopening in a world on Quest 3S.
- [ ] **Check sign-in after closing BitBrowser.** Verify BitLogin approval returns to the original Agents session. With Stay signed in selected, quit the whole app, reopen it and try another message. Record whether approval repeats.
- [ ] **Sharper panel text, if needed.** A separate OpenXR layer is sharper but would sit over the hands; only if the headset shows the text is too soft.

## 1b. Picking a file inside VR

- [x] **Wolvic's file picker as the panel during VR.** The original controller picker opened over a world and Menu cancelled it (Wolvic 0014). Photo and video listing followed in 0021.
- [x] **Larger file previews in BitBrowser and Agents.** Dev [2026-12-21-picker](https://github.com/PR0M3TH3AN/BitBrowser/releases/tag/dev-2026-12-21-picker) shipped the themed Grid and Large views (Wolvic 0114, source `bcf261c`, [installer #161](https://github.com/PR0M3TH3AN/BitBrowser/pull/161)). Nine simulated checks passed.
- [x] **Wolvic's other prompts in VR too.** 2026-12-09, wolvic 0014 (next build): permission questions (microphone, camera, a frame's own storage), `alert` and `confirm` are asked on the browser's panel in VR, titled with the page's address; Menu is no. `prompt()` is answered as cancelled in VR (no typing there yet).
- [ ] **A site's sign-in box (HTTP auth) in VR.** Needs typing; after "Typing into the trusted panel".
- [ ] **Check the picker on the headset.** On Quest 3S, open Agents › + and check thumbnail size, scrolling and selection in Grid and Large. Check that Choose returns the right attachment to the draft, Cancel leaves it unchanged and declining media access is handled clearly. Repeat from a regular site.

## 2. Trusted pairing

- [x] **A window to the room while pairing.** 19j-a (wolvic 0077): on BitLogin's sign-in pages and during a scan, a head-locked passthrough window over everything, with hands and controllers hidden; Back or signing in closes it ([plans/room-window.md](plans/room-window.md)).
- [x] **Grip and point moves the room window.** Wolvic 0082: it opens where it was left; the first two times, a notice says how. The BitPortal Orchestrator's choice for the owner, 2026-12-16.
- [ ] **Room layout off is the old path, and it goes off after a stop** (wolvic 0160). To try: press Fit room, let the windows stand, close BitBrowser from the Quest's menu and open it: they stand as before.
- [ ] **Room layout where one looks for it.** The owner, 2026-12-23: "I don't see the adjustment to make Bitbrowser in my spacial environment". Fit room and Put back stand in the dock while the room is showing (wolvic 0158). Off at first. Once it has opened twice for the owner: on by itself whenever the room is showing, unless they turned it off. Not tried on a headset.
- [ ] **Files, Wallet and BitAgents as one family, with no tab.** The owner, 2026-12-23: "it should be built into the browser", "with all functions everywhere". Built (wolvic 0159), not tried on a headset. Before it goes out: BitLogin's page for `?in=menu` live, and a payment that survives the closing menu tested; Wallet waits for that. Then: BitAgents' page in BitBrowser's colours for `?in=menu`, and the green exception out of [design.md](design.md).
- [ ] **A panel's links and downloads** (wolvic 0161). To try in BitAgents and Files, out of VR and over a world: a link to another site (one line, the panel stays, the tab is there afterwards) and an ordinary download (the question in front, then the file under On this headset).
- [ ] **A link within the panel's own site, but outside its page, ends the panel** (BitLogin: /pair/ and the like; they handle their own cases in `?in=menu`). Nothing to do here unless one is found that they can't.
- [ ] **The engine says no to OVR_multiview2 though the headset's driver offers it.** ANGLE's OpenGL half wants two desktop-only extensions (`renderergl_utils.cpp`, `multiviewViaViewportArray`). Look at it the next time the engine is open; by itself it makes no world faster.
- [ ] **The stick on a held window** (wolvic 0163). The owner, 2026-12-23, about the handle under the dock: "it would be nice if i could adjust the distance of the tabs and size with this little handel atthe bottom.. maybe with the joysticks?" In Room layout it does both, for each window. In the usual layout that handle turns all windows, and pushing the hand out or in changes the distance by 1 m at most.
- [ ] **The line under the dock** (wolvic 0165). The same words of the owner. To try on a Quest: hold the line, stick forward, back, right, left; the page must not scroll and nothing may turn by the stick; press letters at 1.2 m and at 8 m; open the keyboard and the menu at both, they must look as large as usual, and drag the keyboard; catch the line and Put back at 8 m; a second and third window; close BitBrowser and start it again; Put back.
- [ ] **Fit room always in the dock**, also without the room view. Decided 2026-12-23; to build once the build with Room layout has opened on the Quest.
- [ ] **Windows beside the front one stand a little nearer.** They share one curve with a radius of 3.72 m, and the wearer is 4.2 to 5.2 m from the front window: by calculation the side windows look 6% larger at the usual distance and 13% at the furthest. Moved by the line under the dock, the curve follows (wolvic 0166); at the usual place it stays as it is until the owner has seen "Same size".
- [ ] **"Send to page" from a panel.** A page can't be given a file from the headset's list there. Choosing one from the page itself is built for it.
- [ ] **The room window opens only for a scan or a code.** The owner, 2026-12-23, on the Wallet page: "and why do they open the camera???" Built (wolvic 0157): never from the address alone, and it says what it is. BitLogin's page has to have the title "Code for your phone · BitLogin" while a code is on screen; until then a code to type shows without the window. Not tried on a headset.
- [ ] **Later, if wanted: a drawn bar under the room window, with a drag handle and ✕.** Needs a widget that follows the head (Wolvic's head lock turns the whole UI), and a quad layer would trail the passthrough window by a frame; about a day.
- [ ] **On hold: pairing through BitLogin's page in the trusted panel.** Nothing new in the browser; waits for item 1 working on the headset and the NSWP session's agreement, which unpauses BitLogin's phone pairing.

## 3. Keeping the visitor's place on the way out and back

- [ ] **Instant return through a door.** Let a world that ended its VR session into the back-forward cache and carry VR back into it. Weeks, and unknown whether it can be made safe.

## 4. Passkeys in VR

- [ ] **Find out whether passkeys work on the Quest.** Make a test passkey on a WebAuthn test site in BitBrowser (needs PRF for BitLogin).
- [ ] **If not: Android's Credential Manager with a provider on the headset.** Find out whether Horizon OS offers it and a provider can be installed.
- [ ] **If not: the phone as the authenticator (hybrid).** QR in the trusted panel, phone signs over Bluetooth. Weeks to months; could prove impossible. Depends on item 1.

## 5. Arriving faster

- [ ] **Prerender the destination behind the Airlock.** Only after the visitor's Continue or a world approved before, never just looking at a door.

## 6. Typing in VR

- [ ] **Typing into the trusted panel.** Wolvic's VR keyboard over a running world, or the headset's system keyboard where the engine offers it.

## 7. Going back without leaving VR

- [x] **Back stays in VR.** 2026-12-09, wolvic 0014 (next build): with a page before, the left Menu button asks Go back or Leave VR on the browser's own panel; Go back is carried into VR. Without the Airlock: the page before is one the visitor already went to.
- [ ] **Try Back in VR on the headset.** Menu in a world reached through a door: the panel shows, Go back arrives in VR, Menu again stays, Leave VR leaves.

## 8. On the headset: the first runs

- [x] **Install and run the branded build.** Done 2026-12-07 by sideloading through wormhole.app; it runs.
- [x] **BitBrowser's own launch logo.** Wolvic's was still showing; fixed and confirmed on the headset 2026-12-07.
- [x] **The home page's door goes to BitPortal's Cyberspace.** Wolvic patch 0006.
- [x] **A test build's log for headset problems.** Sent to a computer over Wi-Fi, since the Quest blocks connections in ([debug-log.md](debug-log.md)).
- [x] **Find the `/shell/` endless reload.** A renderer killed over on-device speech recognition, then reloaded without end; fixed in chromium 0004, reloads capped in wolvic 0008.
- [x] **Confirm the `/shell/` fix on the headset.** Confirmed 2026-12-08 with the log: it loads once, no renderer killed (APK `bitbrowser-speechfix-2026-12-08.apk`).
- [ ] **Check the icon tile under Unknown Sources.** The first run showed no icon; sideloaded apps may only ever get a plain tile.
- [ ] **Windows that fit your room.** The owner, 2026-12-23: scale them, bring them closer, arrange them, and have them remembered. Built (wolvic 0148), off at first, not tried on a headset ([plans/room-layout.md](plans/room-layout.md)).
- [ ] **Check the responsive home page on a headset.** With two and six saved places, confirm all rows clear the address bar after resizing, the keyboard leaves Search visible and the door opens Cyberspace. Wolvic 0108 is emulated only.
- [ ] **Check the cyberspace room.** Door ahead and the right way up, seams lining up; which face is "ahead" was a guess.
- [ ] **BitPortal checks in BitBrowser (roadmap piece 2).** The room and a door, the `/xr-test/` baseline, rooms with voice, the Foundry, text sharpness, a sign-in window finishing.
- [ ] **Try immersive features on by default (piece 3).** Which actually work in Wolvic's XR device.
- [x] **Try the crossing through a door (piece 4).** Run 5EKYYG, 2026-12-08: cross-site doors carry VR with no press, first frame in about 150 ms ([crossing.md](crossing.md)).
- [x] **Never drop VR between worlds.** 2026-12-08, chromium 0006: every navigation of the frame holding VR is carried, frames included, and a page that ends VR is held 2 s for a door ([crossing.md](crossing.md)).
- [x] **Start on the home page.** 2026-12-08, wolvic 0011: last time's tabs are kept.
- [x] **Airlock no longer stuck behind VR.** 2026-12-08, chromium 0007: first headset try of never-drop VR held VR over BitPortal's airlock, which waited unseen for Continue. A page that doesn't take VR within 3 s of loading is now shown, and its own next navigation carries VR on ([crossing.md](crossing.md)).
- [ ] **Ask BitPortal for an airlock in VR.** So the question at the door is asked inside VR, not on the flat window.
- [ ] **Try never-drop VR on the headset.** Doors inside `/shell/`, the door test's steps 1, 4, 6 and 7, and a world's own Exit VR button (back to flat after 2 s).
- [x] **Stay in VR when a door fails or a world crashes.** 2026-12-09, chromium 0010, wolvic 0014 (next build): the browser's own panel in VR, Go back, Try again, Menu leaves ([crossing.md](crossing.md)).
- [ ] **Try a failed door and a crash on the headset.** A door to an address that doesn't answer, and `chrome://crash` from a world (if the engine allows it there); the panel shows, both choices arrive in VR.
- [x] **One sign-in across worlds: the browser's part.** 2026-12-09, chromium 0010 (next build): a frame's storage permission (`requestStorageAccess`) is remembered and carried through doors. BitLogin's part sent to the Orchestrator.
- [x] **A door walked into in VR opens.** 2026-12-09, chromium 0011, wolvic 0017: found on the headset (the Grove door). A walked door has no press; in VR it now counts. Out of VR a press is still needed.
- [x] **Nostr-address doors.** 2026-12-09, wolvic 0017: sent to `https://portal.bitblocks.network/go/#to=<naddr>` in VR, where BitPortal looks it up. BitBrowser still talks to no relays.
- [x] **Tell the page when a door didn't open.** 2026-12-09, chromium 0012, wolvic 0018. `nswp.navigate` returns a Promise that settles `false` when the visitor stays, the door fails its checks, or it can't open; it never says which, and never settles when they leave. Agreed with the NSWP builder (kit steps them back out and says so in VR).
- [x] **"visible-blurred" while a BitBrowser panel is up.** 2026-12-09, chromium 0012, wolvic 0018. The page's `XRSession.visibilityState`, as the spec means it. Tell the NSWP builder when it lands (its chamber limit drops to 10 s).
- [ ] **Try BitLogin's sign-in through two worlds on the headset.** Once BitLogin asks for its storage; signed in once, still signed in after the door.
- [x] **Facing after a door.** 2026-12-09: the world's to do (turn the spawn to the head on arrival); suggested to the kit through the Orchestrator.
- [x] **Downloading the kit once: design note.** 2026-12-09, [kit-cache.md](kit-cache.md); waits for the headset numbers.
- [x] **Sound in a world you arrive at.** 2026-12-08, chromium 0008: arriving through a door counts as the press Chrome waits for before a page may play sound.
- [x] **A quieter, single test log.** 2026-12-08, wolvic 0012: one process sends it (each line went twice), the headset's repeating noise left out.
- [x] **No false manifest error.** 2026-12-08, wolvic 0013 (next build): Chromium's default manifest for a page without one (BitPortal, the home page) was logged as a parse error; the earlier note blaming BitPortal's manifest was wrong.
- [ ] **Find the site refusing secure connections.** About one a second in the first never-drop run; the log now names the host (chromium 0008).
- [ ] **Frame rate in worlds.** 72 Hz on the Quest 3/3S from wolvic 0020 (was 90: 41 to 54 in the Gallery); measure again. 20 to 40 Hz for up to 2 minutes in Cyberspace and the playground; measure again with the quieter log.
- [ ] **No page loads (2026-12-14 to 12-17): the likely cause, wolvic 0046.** The owner's dev-2026-12-17 log (old engine, 0035/0036 out) showed every navigation starting and never committing, and each renderer killed (signal 9) 0.1–0.15 s after the app zygote forked it. The one start-up change in every failing build and not the 2026-12-11 one is wolvic 2833830's `BitBrowserPlace.load` in `VRBrowserApplication.onCreate`, which runs in every process, and in a renderer starts a network thread to fetch the place file. wolvic 0046 keeps BitBrowser's start-up to the browser's own process. If that build loads pages, the parked items below may not have been at fault: bring them back one at a time anyway, with the log on.
- [ ] **Frame rate per world, on screen and in the log** (asked 2026-12-15; the Orchestrator's design is NSWP docs/backlog/bitbrowser-performance-overlay.md). P1, the log only: wolvic 0047 ([debug-log.md](debug-log.md)); not published until the owner says whether dev-2026-12-17 shows a window. P2: a small counter in 2D browsing, from the "..." menu, off by default. P3: the counter inside WebXR worlds, as its own OpenXR quad layer (the immersive compositing path, so last and carefully). Later: the engine's page processes' memory; a page-declared world title and naddr.
- [ ] **Parked: bring back one at a time, with the owner's log on** (2026-12-15). Every build from 2026-12-14 showed no browser window on his headset (the bar drew; the window's first frame never came), and he won't run more diagnostics, so dev-2026-12-17 backs these out ([frame-rate-plan.md](frame-rate-plan.md), [patches/README.md](../patches/README.md)). Each comes back as its own build, on the site, after he's turned on "Debug log to a laptop"; stop at the first one that blanks the window.
  - chromium 0021 (WebXR hand-off measuring and the compositor surface trim): the top suspect. Backed out by chromium 0025.
  - chromium 0023 (WebGL stereo bounds with the frame; the right-eye viewport fix). Backed out by chromium 0024.
  - wolvic 0036 (the blitter samples the eye bounds; needs 0023). Backed out by wolvic 0043.
  - wolvic 0035's -O2 for Wolvic's native code in test builds. Tried again as wolvic 0133 in 2026-12-22-hands, together with other changes: crashed at the start on the owner's Quest, and opened without it. Out again. Comes back alone, once the cause is mended ([native-compile-settings.md](native-compile-settings.md)).
  - The frame-rate builds A–D and their measurements (the Cathedral `?meter`), and the immediate-copy toggle: after the above are back.
  - Also: the 8899 log server should close its socket when the log is turned off (it answers nothing, but stays bound until a restart).
  - ~~Also: when the app dies on an uncaught exception, push the debug log's pending lines first (a guard around the default handler).~~ Done in wolvic 0048. 2026-12-15 00:43: the app process ended half a second into an in-app update, and its last lines never reached the laptop (that time it was the owner installing 18 from the site, which replaces the running app; a real crash would hide the same way).
- [ ] **Every one of our worlds, once per kit release.** Arcade, cathedral, foundry, gallery, grove, library, observatory, playground, portal, starter, tour, workshop: loads, Enter VR on the first press, hands show, a door out keeps VR; results to the Orchestrator (BitPortal Orchestrator, 2026-12-09).
- [ ] **Measure against the Quest's own browser.** The Cathedral (does the tab stay), Cyberspace's Feed, the Grove: frame time, memory, arrival time; then a design note only on caching the kit's shared files, its privacy and Meta's terms (BitPortal Orchestrator, 2026-12-09).
- [ ] **Verify the native door cover on Quest 3S.** Run the [paired Chromium 0038 and Wolvic 0092 checks](carry-frames.md), including both eyes, redirects, panels, recovery and twenty hops.
- [ ] **Twenty doors in a row.** Is the crossing stable over many doors, and does Wolvic's interface look right afterwards.
- [ ] **Try bridge milestones 1 and 2.** `window.nswp`, the Airlock, the arrival tick box, with `tests/nswp/`.
- [ ] **Leave VR when the world has frozen.** A world ends its session at its next frame, so if it has hung, Leave VR waits for it, in a world or at the loading door. The headset side should end VR without the page. Found reading the code, 2026-12-21; not seen on a headset ([crossing.md](crossing.md)).
- [ ] **Tune the crossing's waits.** 45 s and 15 s are give-up limits; the log now times each crossing (chromium 0014): read them after the next test.
- [x] **A build without the test log for anyone else.** 2026-12-09: the release build type, no test log, no collector address in it; signed with the debug key until the owner decides on BitBrowser's own ([debug-log.md](debug-log.md)).
- [ ] **Try the release build on the headset once.** It's minified, which the test builds aren't; check a door, the panel and a failed door before giving it to anyone.

## 9. The Airlock and the bridge, later

- [ ] **On hold: the Airlock's designed look and chamber.** Waits for the owner's decisions from pictures (roadmap piece 5).
- [ ] **Make the browser's own layer unmistakable.** So a world can't draw a copy; still open in the browser spec.
- [x] **A countdown for a world approved before.** 2026-12-09, wolvic 0014 (next build): a site the visitor continued to in this run goes on after 3 seconds, unless it has a warning; Stay, Menu or the tick box stops it. Forgotten when the browser closes.
- [x] **The vouching check.** 2026-12-16, wolvic 0084: a door card's announcement, checked by NSWP-01's four "Verified" rules against the destination's `/.well-known/nswp.json` (fetched while the Airlock shows); verified reads "As <host> describes itself", with no badge, and a changed key is told.
- [x] **The door's card.** 2026-12-16, chromium 0037, wolvic 0084: title, summary and a hash-checked picture from `nswp.navigate`'s third argument, "As <host> describes it". Shown when the Airlock shows; a door that checks out still opens straight through (BitPortal Orchestrator, 2026-12-16).
- [ ] **Possible setting: the card on every door.** Off by default: a door with a card would stop at the Airlock to show it, even when it would open straight through (BitPortal Orchestrator, 2026-12-16).
- [ ] **`naddr` doors.** Opening a Nostr-address door needs relays the browser doesn't talk to yet.
- [x] **Settings the browser keeps itself.** 2026-12-09, wolvic 0014 (next build): turn, hand and view narrowing in Settings, Controllers, sent by the browser in every shared arrival ([arrival.md](arrival.md)). Seated or standing waits for a kit setting.
- [x] **The microphone carries through a door.** 2026-12-08, chromium 0008: allowed in one world, the next world through a door isn't asked again; for this run only ([crossing.md](crossing.md)). Asked by the owner and (BitPortal Orchestrator, 2026-12-09).
- [ ] **A visitor's choices carry across doors.** Comfort, turning, hand, seated or standing, joined to the permission prompts in 1b (BitPortal Orchestrator, 2026-12-09).
- [ ] **The Airlock shows the world's details.** Title and logo, then pictures, video and words from its announcement (the `logo` and `media` tags, NSWP door-title-and-world-details.md §2–3), beside the vouching check (BitPortal Orchestrator, 2026-12-09).
- [x] **The operators' block lists at the Airlock.** 2026-12-16, wolvic 0086: read from BitPortal's static file of the operators' signed lists (no relays), checked against the pinned key, matched by the blocked world's own signed announcement and through the destination's own manifest; a warning with Go back and Go anyway, never straight through (BitPortal Orchestrator, 2026-12-16). Was: The lists Cyberspace honours (BitGate's; BitPortal src/shared/blocked.ts): a blocked world stopped with plain words, like safe browsing (BitPortal Orchestrator, 2026-12-09).
- [ ] **Worlds found only through doors.** A world tagged `["discovery", "doors"]` (NSWP-01, NSWP-08) is left out of tiles, suggestions and the search list; a door, history, saved places and its exact address still open it (BitPortal Orchestrator, 2026-12-09).
- [x] **Per-site memory for the share box.** 2026-12-16, wolvic 0085: a choice the visitor changed for a site is kept for its later doors, straight through; outside private windows, under the default sharing setting; Forget answers clears it (BitPortal Orchestrator, 2026-12-16).
- [x] **BitBrowser's own loading animation.** 2026-12-08, wolvic 0012: the neon door with bits rising through it, in place of Wolvic's hexagons.
- [ ] **An Airlock for the crossing's waiting screen.** The door animation today.
- [ ] **Try `CanvasDrawElement` as a second way for the kit's menu picture.** Not tried.

## 10. Making it BitBrowser, and getting it to people

- [x] **Its own name, package, icon, home page and cyberspace room.** 2026-12-04 ([brand.md](brand.md)).
- [x] **Cyberspace as the default search engine, changeable in Settings.** 2026-12-08, Wolvic patch 0009; the home page searches with the visitor's choice.
- [x] **A clean launch: curved panel, toolbar hidden, the door straight into VR.** 2026-12-08, chromium 0005, wolvic 0010 ([brand.md](brand.md)).
- [x] **BitBrowser in the user agent.** 2026-12-08, wolvic 0012: `BitBrowser/1.x Wolvic/1.x`; Wolvic's token kept for sites that look for it.
- [ ] **BitBrowser's own first-launch screens, not Wolvic's** (the owner, 2026-12-11, from the headset). A first launch shows Wolvic's Terms of Service, then its Privacy Policy: Wolvic's logo, Igalia's terms ("the Wolvic name or logo", the Crash Reporter's feedback to Igalia) and "Close Wolvic" on Disagree (`LegalDocumentDialogWidget`, `terms_service_content.xml`, `privacy_policy_content.xml`). They're Igalia's documents, so they can't just be renamed: BitBrowser needs its own text. Done 2026-12-11 in wolvic 0026, for the next build: one screen, "Welcome to BitBrowser", with Start and a Licences link (the Orchestrator chose the way and the words for the owner); a test build adds a line saying it sends a debug log to the computer that built it. Settings shows the licences and no Privacy Policy, and Wolvic's logo is BitBrowser's throughout. Not yet seen on the headset: it shows on a fresh install.
- [ ] **Sign in with BitLogin at first launch, and a BitLogin section in Settings** (the owner, 2026-12-15: "Can we have bitbrowser offer the user to login when its first launched? And there should be a login with bitlogin section in the settings."). In the Orchestrator's shape:
  - The "Welcome to BitBrowser" screen (wolvic 0026) gets one main button, "Sign in with your phone", and a quieter "Not now". Sign in opens https://bitlogin.network/headset/, where its scan button (`nswp.scanCode`, wolvic 0057–0061) reads the phone's QR code. "Not now" never asks again at launch.
  - Settings gets a "BitLogin" section near the top: "Sign in with your phone" (the same page), "Your BitLogin account" (https://bitlogin.network/connect/), and a line saying sign-in works in every world that uses BitLogin. The signed-in state is left to BitLogin's page: BitBrowser doesn't hold it.
  - BitBrowser still holds no keys, signer or account data; it only opens BitLogin's pages, and in VR it's BitBrowser's own panel.
  - Done in wolvic 0065, for the next dev build (19f). Not yet seen on the headset.
  - And no Allow in any world (the owner: "one identity known in every world, no per-world prompts"): wolvic 0066 makes https://bitlogin.network a sign-in site from the start, so its frame has its storage access already. Settings › Privacy › Forget answers takes it back.
- [ ] **No controller screen before the first world** (the owner, 2026-12-11, from the headset: its controllers weren't the Quest's). Done in wolvic 0027, for the next build: Wolvic's black room with "Exit WebXR" and "Press any other button to continue" is gone, and a world goes straight into VR with its controllers (the Orchestrator's choice; the Menu button and the kit cover the controls). Not yet seen on the headset.
- [ ] **Dev builds, with the drop page beside the home page** (the owner, 2026-12-11: no typing the test server's address on every fresh install). Done in wolvic 0028, for the build after 0027, in the Orchestrator's shape. A build with a debug-log address is "BitBrowser Dev" in the library and on the welcome screen. On start it opens the drop page in a second window beside the home page, unless a tab already has it. Not yet seen on the headset.
- [ ] **Tabs one press away** (the owner, 2026-12-11: "can bitbrowser support tabs?"). (a) Done in wolvic 0029: ☰ has Tabs, and the panel shows over the window with the toolbar hidden. The same patch puts a dev build's two windows evenly side by side. Not yet seen on the headset.
- [x] **Tabs inside a world** (wolvic 0030; not yet run on the headset). Tabs in the Menu-button question shows the tabs panel over the world, as Settings is. Picking the world's own tab closes the panel. Picking another tab, or New tab (the home page), leaves VR for it. The world stays in its tab with its Enter VR.
- [ ] **Phone sign-in: back into VR, and the world awake** (the owner, 2026-12-11: "didn't pull me back … world didn't take it"). chromium 0017 and wolvic 0030: the world stays awake under its sign-in window; when that window closes itself after success, the world is granted one way back into VR (sessiongranted). The world goes back in only once the NSWP kit enters VR on every `sessiongranted`, not just the first (asked of the kit). Test builds log each message's `t` and `nonce` for BitLogin. Built 2026-12-11 (bitbrowser-signin-vr, SHA-256 2043e460…bcd86); not yet run on the headset. Kit 0.153.0 honours every grant.
- [ ] **A reload in VR stays in VR, and a page can tell** (NSWP 1561, the builder's question, 2026-12-11: a laptop build reloads the page by itself; in a headset the kit leaves the reload to a press, because a reload ends VR). Probably already true in every BitBrowser build, not only Dev: a reload is a navigation of the frame holding VR, and since 2026-12-08 every such navigation is carried (chromium 0001/0006, `ShouldCarryImmersiveSessionAcrossNavigation` returns true), so the reloaded page gets `sessiongranted`. Not yet tried on the headset with `location.reload()`. The patch: (1) try it, and if the reload isn't carried, carry it; (2) add `"vr-reload"` to the names `nswp.can()` answers true (wolvic/renderer/bitbrowser_nswp_bridge.cc, next to `"windows"`), in every build, so the kit reloads by itself only where `nswp.can("vr-reload")` is true. A `can()` name rather than a Dev-only flag: it's the browser's rule, not a test feature, and it fits the existing `can()` probe.
- [ ] **Later: BitBlocks's own featured worlds.** The old new-tab page (Settings › Display, or `chrome://newtab`) listed Wolvic's announcements, its featured sites and heyVR's games. Wolvic 0141 stopped fetching them at every start, so it shows a Cyberspace row and the visitor's own top sites. A list of ours would go in the app or on browser.bitblocks.network.
- [ ] **Try the clean launch on the headset.** The door lands in Cyberspace in VR with no second press; ☰ has Settings and Show toolbar.
- [ ] **Try the Cyberspace search on the headset.** Settings lists it, the home page and address bar use the chosen engine.
- [x] **BitBrowser's own signing key: made; the owner holds it.** 2026-12-11: RSA 4096, alias `bitbrowser`, certificate SHA-256 `47:7C:4E:16:A8:C9:3E:A1:5B:9B:D6:FE:0E:5C:74:B3:DA:D3:FB:CD:AE:AD:9D:E5:EA:10:27:CE:84:11:A5:FF` ([updates.md](updates.md#the-signing-key)). Signing a release with it is the owner's step each time; test builds keep the debug key.
- [x] **The release-signing key (for the manifest): made; the owner holds it.** 2026-12-14: ed25519, fingerprint `SHA256:lsGnVXWiS5spLwLn87rkkP+EiwhalQLtHTUBPmPxUHo`, signatures with `ssh-keygen -Y sign`, namespace `bitbrowser-release` ([updates.md](updates.md#the-release-signing-key-the-manifest)). The in-app check waits for the update feature.
- [ ] **Updating from inside BitBrowser.** A notice when a new version is out, Install, the headset's own prompt. Design note: [updates.md](updates.md). Waits for the signing key, a release-signing key and published releases.
- [ ] **On hold: the two fork repositories in the owner's GitHub.** Waits for the owner's yes, agreed as "after a crossing works on the headset".
- [ ] **A written way to take each Chromium and Wolvic release.** A standing cost: every security fix, for as long as people use it.
- [ ] **The cyberspace room on PICO and other platforms.** They need compressed versions of the faces.
- [ ] **Builds for PICO, Android XR, Steam Frame and SteamVR.** After the Quest.
- [ ] **One release for every platform: Quest, Linux, Windows.** The owner, 2026-12-23; after the Quest speed tests. The plan: [plans/every-platform.md](plans/every-platform.md).
- [ ] **Sideloading for testers.** SideQuest or similar, after signing.
- [ ] **On hold: Meta's Horizon Store.** Waits for the owner's decision and a Meta developer organisation in their name.
- [x] **Doors straight through by default** (the owner, 2026-12-09: "total immersion, every world part of the same place"). Airlock once with a note, then only for doors that fail their checks; Settings › Privacy › Ask at each door. Mic carried. chromium 0013, wolvic 0019.
- [ ] **Your computers over every world** ([your-computers.md](your-computers.md)): Where to? opens BitPortal's own Your computers page in a browser-owned panel; no signer in the browser. Planned 2026-12-09; build after BitPortal's menu lands.
- [x] **A door handed `ask: true` always shows the Airlock** (NSWP kit 0.148.0; chromium 0015, wolvic 0022): the engine keeps `ask`, the Airlock asks for that crossing only, and `ask` never reaches the arrival or the saved setting. Built 2026-12-09 (bitbrowser-ask); not yet run on the headset.
- [x] **Just do the thing** (the owner, 2026-12-09: "these are annoying. can we make the ui just do the thing and not need conf by default?"). Wolvic 0024: the microphone and saved sign-ins (any frame) are given without a question; Settings, Privacy, "Ask before using the microphone or saved sign-ins" (off) asks again; the camera still asks. In VR a page's leave-page question is answered Leave (it was hidden behind the world and left Go back stuck). Not yet run on the headset.
- [x] **Photos in the picker and typing into a page** (wolvic 0023): seen working on the headset 2026-12-09 (25 photos listed; notes typed and sent from the drop page).
- [ ] **The left Menu button's "Where to?" card**: the owner found it annoying. Open: go back at once on a press, with Where to? on a hold? Waiting on his word.
- [ ] **Check Ladybird again** (next: 2027-12, or when it ships WebGL 2, WebRTC and Android): [platforms.md](platforms.md), "A second engine later".
- [ ] **Keyboard dictionaries from our own address.** 12 dictionaries and 44 surroundings still come from igalia.github.io when chosen or needed; if that address goes, English suggestions go too. Host the dictionaries ourselves, their licences checked first. The pictures can wait: several are for non-commercial use only.
