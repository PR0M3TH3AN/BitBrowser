# BitBrowser TODO

One line per thing to do. `[x]` is done. **On hold** says what it waits for.
Why each one matters, and what the code says, is in [seamless.md](seamless.md)
(items 1 to 7) and [roadmap.md](roadmap.md). Rewritten 2026-12-08 at the
BitPortal Orchestrator's request, so the owner's backlog page can show each
item. Nothing below has been confirmed on a headset unless it says so.

The line still holds ([meta-terms-checklist.md](meta-terms-checklist.md)):
every item is generic browser work. The browser never holds a key, never draws
a payment, never learns what BitLogin is.

## 1. A trusted panel over the world

- [x] **Milestone 1: a page-opened window as a panel over a running world.** Built 2026-11-25; hands drawn over it, input to the panel, closes on `window.close()` or Menu ([trusted-panel.md](trusted-panel.md)).
- [ ] **Try milestone 1 on the headset.** First question: is the text readable when drawn into the VR frame.
- [ ] **Address and lock drawn by the browser above the panel.** From the window's real origin.
- [ ] **The visitor's secret.** A picture or word chosen once, shown only on the browser's own layer.
- [ ] **Hold left Menu for the browser's own layer.** A short press stays Back; how long a hold is for the headset to say.
- [ ] **Sharper panel text, if needed.** A separate OpenXR layer is sharper but would sit over the hands; only if the headset shows the text is too soft.

## 1b. Picking a file inside VR

- [ ] **Wolvic's file picker as the panel during VR.** Put `FilePromptWidget` in the scene drawn during a session, controllers to it, Menu cancels.
- [ ] **Wolvic's other prompts in VR too.** Permission requests, `alert` and `confirm`, a site's sign-in box.
- [ ] **Check the picker on the headset.** Readable at that distance, and does it see the files the visitor expects.

## 2. Trusted pairing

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

- [ ] **Back stays in VR, through the Airlock.** Instead of leaving immersive mode (`VRBrowserActivity.onBackPressed`). After the Airlock and item 3.

## 8. On the headset: the first runs

- [x] **Install and run the branded build.** Done 2026-12-07 by sideloading through wormhole.app; it runs.
- [x] **BitBrowser's own launch logo.** Wolvic's was still showing; fixed and confirmed on the headset 2026-12-07.
- [x] **The home page's door goes to BitPortal's Cyberspace.** Wolvic patch 0006.
- [x] **A test build's log for headset problems.** Sent to a computer over Wi-Fi, since the Quest blocks connections in ([debug-log.md](debug-log.md)).
- [x] **Find the `/shell/` endless reload.** A renderer killed over on-device speech recognition, then reloaded without end; fixed in chromium 0004, reloads capped in wolvic 0008.
- [x] **Confirm the `/shell/` fix on the headset.** Confirmed 2026-12-08 with the log: it loads once, no renderer killed (APK `bitbrowser-speechfix-2026-12-08.apk`).
- [ ] **Check the icon tile under Unknown Sources.** The first run showed no icon; sideloaded apps may only ever get a plain tile.
- [ ] **Check the home page in the window.** Readable, the door animation runs, Go and Search Cyberspace work.
- [ ] **Check the cyberspace room.** Door ahead and the right way up, seams lining up; which face is "ahead" was a guess.
- [ ] **BitPortal checks in BitBrowser (roadmap piece 2).** The room and a door, the `/xr-test/` baseline, rooms with voice, the Foundry, text sharpness, a sign-in window finishing.
- [ ] **Try immersive features on by default (piece 3).** Which actually work in Wolvic's XR device.
- [x] **Try the crossing through a door (piece 4).** Run 5EKYYG, 2026-12-08: cross-site doors carry VR with no press, first frame in about 150 ms ([crossing.md](crossing.md)).
- [x] **Never drop VR between worlds.** 2026-12-08, chromium 0006: every navigation of the frame holding VR is carried, frames included, and a page that ends VR is held 2 s for a door ([crossing.md](crossing.md)).
- [x] **Start on the home page.** 2026-12-08, wolvic 0011: last time's tabs are kept.
- [ ] **Try never-drop VR on the headset.** Doors inside `/shell/`, the door test's steps 1, 4, 6 and 7, and a world's own Exit VR button (back to flat after 2 s).
- [ ] **Stay in VR when a door fails or a world crashes.** Today the shell's windows come back.
- [ ] **Twenty doors in a row.** Is the crossing stable over many doors, and does Wolvic's interface look right afterwards.
- [ ] **Try bridge milestones 1 and 2.** `window.nswp`, the Airlock, the arrival tick box, with `tests/nswp/`.
- [ ] **Tune the crossing's 45-second wait.** A guess; the headset will say.
- [ ] **A build without the test log for anyone else.** The debug build's log shows visited addresses to the home network.

## 9. The Airlock and the bridge, later

- [ ] **On hold: the Airlock's designed look and chamber.** Waits for the owner's decisions from pictures (roadmap piece 5).
- [ ] **Make the browser's own layer unmistakable.** So a world can't draw a copy; still open in the browser spec.
- [ ] **A countdown for a world approved before.** Today every door is one press on Continue.
- [ ] **The vouching check.** `manifests.json` publishers and a world's announcement, shown in the Airlock.
- [ ] **`naddr` doors.** Opening a Nostr-address door needs relays the browser doesn't talk to yet.
- [ ] **Settings the browser keeps itself.** Comfort, turning, hand, seated or standing kept by the browser and sent itself, so a world can't change them on the way.
- [ ] **Per-site memory for the share box.** Remember a visitor's choice for a site.
- [ ] **An Airlock for the crossing's waiting screen.** It is Wolvic's spinner today.
- [ ] **Try `CanvasDrawElement` as a second way for the kit's menu picture.** Not tried.

## 10. Making it BitBrowser, and getting it to people

- [x] **Its own name, package, icon, home page and cyberspace room.** 2026-12-04 ([brand.md](brand.md)).
- [x] **Cyberspace as the default search engine, changeable in Settings.** 2026-12-08, Wolvic patch 0009; the home page searches with the visitor's choice.
- [x] **A clean launch: curved panel, toolbar hidden, the door straight into VR.** 2026-12-08, chromium 0005, wolvic 0010 ([brand.md](brand.md)).
- [ ] **Try the clean launch on the headset.** The door lands in Cyberspace in VR with no second press; ☰ has Settings and Show toolbar.
- [ ] **Try the Cyberspace search on the headset.** Settings lists it, the home page and address bar use the chosen engine.
- [ ] **On hold: signing with BitBrowser's own key.** Waits for the owner to decide where a key that must never be lost is kept.
- [ ] **On hold: the two fork repositories in the owner's GitHub.** Waits for the owner's yes, agreed as "after a crossing works on the headset".
- [ ] **A written way to take each Chromium and Wolvic release.** A standing cost: every security fix, for as long as people use it.
- [ ] **The cyberspace room on PICO and other platforms.** They need compressed versions of the faces.
- [ ] **Builds for PICO, Android XR, Steam Frame and SteamVR.** After the Quest.
- [ ] **Sideloading for testers.** SideQuest or similar, after signing.
- [ ] **On hold: Meta's Horizon Store.** Waits for the owner's decision and a Meta developer organisation in their name.
