# BitBrowser beyond the headset: phone, TV, desktop and iOS

**Asked:** 2026-12-09, by the owner: BitBrowser as an Android app and a
desktop app too, "an immersive browser for mobile and desktop" that keeps
moving from site to site seamless; Android TV so sites such as bitvid serve
to TV screens, with the remote, motion remotes and any USB controller;
desktop on **Linux, Windows and macOS**; **iOS if possible.** **Planned, not
started.** The headset comes first; this follows once it is polished.

## One engine, a shell for each place

BitBrowser is two layers, and only one of them is tied to the headset:

- **The engine:** Chromium with BitBrowser's patches (`patches/chromium`):
  `window.nswp` and its doors, what a visitor carries and how it is
  cleaned, sign-ins and the microphone carried through doors,
  `sessiongranted`. Chromium builds for Android, Android TV, Linux, Windows
  and macOS, so these patches carry over with platform work but no redesign.
- **The shell:** Wolvic's VR interface (`patches/wolvic`): panels in 3D,
  Where to?, the Airlock card, the VR keyboard. Each new place needs its own
  shell that draws the same pieces (the Airlock, the door questions,
  settings) as flat or TV screens.

What stays the same everywhere: the owner's rules (no Bitcoin, payment code
or signer in the browser; BitLogin signs in its own page), "just do the
thing" by default, doors straight through, and the same NSWP behaviour, so a
world can't tell which BitBrowser it is in except by what the device can do.

## The places, in the order recommended

### A. Android phone and tablet (first)

- **Why first:** BitBrowser already builds its engine for Android, so a
  phone app is a new flat shell on the same build. About **a few weeks**.
- **Worlds:** full screen, touch to look and walk (the kit's touch form,
  `carried.form = "touch"`, already exists). Phone AR through the camera
  (WebXR `immersive-ar` on ARCore) is possible later.
- **Ships:** sideloaded first; the Play Store is the owner's call.

### B. Android TV (with A, one build)

- **Mostly A with a TV shell:** a launcher entry for the TV home screen, a
  ten-foot layout for the browser's own screens, full screen by default.
- **The remote's arrows:** Chromium's built-in spatial navigation moves focus
  between links and buttons, with a large focus highlight. Needs tuning
  and testing on real boxes.
- **Motion ("air mouse") remotes** usually appear as an ordinary mouse
  pointer: expected to work as they are.
- **USB and Bluetooth gamepads** reach pages through the standard Gamepad
  API on Android and desktop already. Walking and turning with a gamepad
  belongs in the NSWP kit, so every world gets it in every browser: an ask
  for the kit, not the browser.
- **Media:** media keys and the remote's play and pause reach the page.
  For bitvid, the browser gives full screen and the remote; a layout that
  reads from the couch is bitvid's own.
- **About a few weeks on top of A.**

### C. Desktop: Linux, Windows and macOS

- **The engine** builds on all three. The patches need porting where they
  touch Android-only code (most are in shared Blink and browser code).
- **The shell:** a desktop window with the same Airlock and settings.
  Worlds at a desk use mouse, keyboard and gamepads; PC VR headsets reach
  WebXR through OpenXR on Windows (and SteamVR on Linux), a later step.
- **Per system:** an installer, code signing (Windows Authenticode, Apple
  notarization with an Apple developer account) and automatic updates.
- **Order:** Linux first (the build machine is Linux), then Windows, then
  macOS (needs a Mac to build and sign).
- **About months, not weeks,** most of it packaging, signing and updates
  rather than browser features.

### D. iOS: doable, but as a different engine

- **Apple's rule:** outside the EU and Japan, every iOS browser must use
  Apple's WebKit. Chromium, and so BitBrowser's engine patches, can't ship
  there. In the EU and Japan Apple lets other engines in under its own
  entitlement and conditions.
- **So, iOS in two possible shapes:**
  1. **A WebKit app everywhere (realistic):** a native shell around WebKit
     that gives pages `window.nswp` as injected script and draws the Airlock
     natively. Doors, carrying settings and BitLogin can work this way. What
     can't: WebXR, which iOS WebKit doesn't offer, so worlds run as full
     screen 3D with touch, not in a headset; and anything the engine patches
     do deep inside Chromium has to be rebuilt in the shell, where it can.
  2. **Chromium in the EU and Japan only:** possible, heavy, and serves only
     those regions. Not recommended first.
- **About months,** and a second engine to keep up for good.

## What it costs to keep up

A browser must take Chromium's security releases promptly, on every place it
ships. Each place multiplies that. Before the second place ships:

- **Automated rebuilds:** rebase the patches on each Chromium release, build
  every platform, run the tests, and flag what broke.
- **One patch set** kept platform-neutral where possible, with
  platform-only patches kept apart.

## Decisions for the owner

| When | What |
|---|---|
| Before A | Go ahead, after the headset build is polished |
| A | Play Store or sideload only; the Android signing key (shared with the headset's or not) |
| B | Which TV boxes to test on |
| C | An Apple developer account and a Mac for macOS; a Windows code-signing certificate |
| D | Whether to build the WebKit iOS app, knowing worlds there are 3D on the screen, not in a headset |
