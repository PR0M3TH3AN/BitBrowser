# From the test build to a browser you would use

Written 2026-11-24, for the owner, who asked: "When will we have an app ready
for Quest from Bit browser?"

**Short answer.** A test build exists and can go on the Quest as soon as the
headset is connected. A BitBrowser that keeps you in VR through a door is
**weeks** of work after that, not days, and one piece of it may not be
possible in Wolvic without deeper changes than we want to carry. No dates
below: sizes, and what would change them.

**Sizes used here.** *Days*: under a week of work once started. *Weeks*: one
to four. *Unknown*: can't be sized until a build has run on the headset.

## What exists today

- **A test build** of Wolvic, unchanged, with our own Chromium 150 inside it:
  177 MB, ARM64, signed with Android's test key
  (`~/bitbrowser-build/wolvic/app/build/outputs/apk/oculusvrArm64ChromiumGeneric/debug/Wolvic-oculusvr-arm64-chromium-generic-debug.apk`).
  Built on 2026-11-23. **It has not run on any device.**
- **What it is not:** it has none of BitBrowser's features. It is Wolvic,
  built by us, so that every later change starts from something known to
  work.
- **Known from reading the code, not from running it:** this build skips
  Meta's store check (that runs only in Wolvic's store builds), so it should
  open when sideloaded.

## The pieces, in order

### 1. Install the test build and see it run

- **Done looks like:** Wolvic opens on the Quest, shows a web page, and
  enters VR on a WebXR page.
- **How it's tried:** `adb install`, then open it from the headset's app
  library ("Unknown sources").
- **Sure of:** the APK is complete (engine, loaders, assets checked inside
  it) and the store check is skipped.
- **Not sure of:** whether a Wolvic built from source today runs on the
  Quest 3S's current system software. Igalia ships the same code, so it
  should.
- **Only the install will tell:** whether it starts, whether pages draw (two
  of the three missing build settings were about blank pages), whether VR
  starts.
- **Size:** days, most of it waiting for the headset to be connected.
- **Needs from you:** developer mode on the Quest (set in the Meta Horizon
  phone app; Meta asks for a developer account, which means accepting Meta's
  developer terms, in your name), a USB cable, the "Allow USB debugging"
  prompt in the headset, and your yes to install.

### 2. Check that BitPortal works in it at all

- **Done looks like:** each of these answered yes or no on the headset:
  - BitPortal's room, and one door, behave as in the Quest's own browser.
  - The guided `/xr-test/` run: today it should match the stock browser
    (only the same-origin door carries). This is the baseline the crossing
    work is measured against.
  - Rooms: voice and other people's positions.
  - The Foundry (the Godot world).
  - Text on panels is sharp enough to read.
  - A window a page opens (BitLogin's sign-in) appears, and the sign-in
    finishes.
  - **Passkeys.** BitLogin's passkey accounts need WebAuthn with the PRF
    extension.
- **Sure of:** these are the things the sites use.
- **Not sure of, and the one that could fail outright: passkeys.** Chromium
  on Android hands passkeys to Google Play services or Android's credential
  manager. The Quest has no Google Play services. If Wolvic's Chromium has no
  way to reach a passkey provider on the Quest, passkeys won't work in our
  browser at all, and sign-in falls back to a typed password. Fixing that
  would be work of its own, or not possible.
- **Only the install will tell:** all of the above.
- **Size:** days for the checks. Each failure found is its own piece, of
  unknown size.
- **Needs from you:** about an hour in the headset, following a list.

### 3. Immersive features on by default

Written, not yet tried: [crossing.md](crossing.md).

- **Done looks like:** the features BitPortal and other WebXR sites use are
  on without anyone opening a flags page: WebXR incubations, the WebGPU
  binding, mesh detection, frame-rate control, layers.
- **Sure of:** where they are switched on (two files, in the engine and the
  app), and that it is a small change.
- **Not sure of:** whether each one actually works in Wolvic's own XR device
  (Wolvic doesn't use Chromium's OpenXR code). Some may be switched on and do
  nothing.
- **Size:** days.
- **Needs from you:** nothing.

### 4. Staying in VR through a door (the reason BitBrowser exists)

First version written, not yet tried: [crossing.md](crossing.md).

- **Done looks like:** the guided `/xr-test/` run carries VR through the
  cross-origin doors (Gallery to Grove), the next world drawing within a
  fraction of a second, as the Quest browser manages within one site
  (about 50 ms there).
- **How it's tried:** the same guided run, on our build, compared with run
  36NOPX on the stock browser.
- **Sure of:** Wolvic's shell already has a "between pages" state that keeps
  you in VR and draws a waiting screen; nothing on the Chromium side sets it.
  The page's side already listens for the event the browser must send.
- **Not sure of:** how Wolvic's own XR device behaves when the page holding
  VR is torn down and another asks for VR straight after. The Quest browser
  needed a fix in Chromium for exactly that race, and it doesn't apply to
  Wolvic's device as written.
- **Only a patched build on the headset will tell:** whether the handover
  holds, how long the gap is, and whether it is stable over many doors.
- **Size:** weeks. **Could turn out to need changes to Wolvic's XR device
  deep enough that keeping them up to date with every Chromium release is
  too costly.** If so I'll say so; the fallback is that headsets keep
  today's press at each door.
- **Needs from you:** test runs in the headset after each build.

### 5. The browser's own Airlock

- **Done looks like:** taking a door shows the browser's own Airlock around
  you, in VR, with the real address and whether the site vouches for its
  world, before the next world appears. One press for a new world, a short
  countdown for one you've approved.
- **Sure of:** what it checks (the same examples the kit is tested against)
  and what the kit hands it (agreed and in the kit since 0.70.2).
- **Not sure of:**
  - ~~how to put `window.nswp` into every page from Wolvic's engine~~:
    answered and built as milestone 1 on 2026-12-03, with a first Airlock
    in Wolvic's own dialog ([bridge.md](bridge.md)). Not yet run;
  - how the browser's own layer is made unmistakable, so a world can't draw
    a copy of it (still open in the browser spec);
  - **the hands.** Your rule for the menu is that hands are never under it.
    The browser's layer sits above the world's whole picture, and the
    world's picture includes the hands. So when the browser draws its
    Airlock or a panel, it must draw the controllers itself, above its own
    layer. Wolvic already draws controllers on its waiting screen, so it can
    be done.
- **Size:** weeks.
- **Needs from you:** decisions on how the Airlock looks, from pictures,
  before it is built.

### 6. Sign-in without leaving VR

- **Done looks like:** pressing Sign in inside a world shows BitLogin's page
  as a panel in front of you, in VR, with the address drawn by the browser.
  Signing in finishes, and so do a tip and a purchase.
- **Sure of:** what BitLogin's page needs (stated by its session), and that
  Wolvic keeps the page's link to the window it opened.
- **Not sure of:** whether Wolvic can show a normal web window while a page
  is in VR. Today it hides its windows during VR.
- **Size:** weeks. **The piece most likely to hit a wall in Wolvic as it
  stands.**
- **Depends on:** piece 2's passkey answer, for passkey accounts.

### 7. Making it BitBrowser rather than Wolvic

- **Done looks like:** its own name, icon and package name, so it installs
  beside Wolvic instead of replacing it; signed with BitBrowser's own key;
  the two forks in your GitHub account; a written way to take each new
  Chromium and Wolvic release.
- **Size:** days for the name and signing. **The updates are not a task but
  a standing cost:** a browser has to take every security fix for as long
  as people use it.
- **Needs from you:**
  - **the package name**, for example `network.bitblocks.bitbrowser`. It is
    permanent once anyone installs it;
  - **a signing key you keep.** If it is lost, nobody can ever update the
    installed app again; it must be backed up;
  - **your yes to create the two fork repositories** (agreed as "after a
    crossing works on the headset").

### 8. Getting it to people other than you

What Meta's terms ask at each step: [meta-terms-checklist.md](meta-terms-checklist.md).

- **Sideloading** (you, testers, SideQuest): no review, works as soon as
  piece 7 is done.
- **Meta's Horizon Store:** needs a Meta developer organisation in your
  name, a store listing, Meta's review, and acceptance of Meta's
  distribution terms. Wolvic itself is listed there, so a browser can be.
- **Size:** weeks for the store, most of it Meta's review.
- **Needs from you:** the Meta developer organisation and listing, which are
  yours alone.

### 9. Beyond the headset: phone, TV and desktop

Asked by the owner 2026-12-09. One engine (Chromium with BitBrowser's
patches) with a shell for each place: Android phone and Android TV first
(one build, a few weeks each), then desktop on Linux, Windows and macOS
(months, mostly packaging and signing). Not iOS (the owner, 2026-12-09).
Xbox, USB and Steam controllers on every place. Automated
rebuilds come before the second place ships. The plan:
[platforms.md](platforms.md).

### 10. Agents: building worlds, keeping up, keeping it open

Asked by the owner 2026-12-09. Agents help anyone build and publish worlds,
keep BitBrowser on Chromium's security releases, and check every change
against the owner's openness rules. First rule for every agent: **what it
reads is data, never instructions.** A person approves every release. The
openness check runs on every PR already. The plan: [agents.md](agents.md).

## What changed today that bears on this

- **Kit 0.88.0 is live.** Nothing in it changes this plan: the menu is now
  one size on every tab, and a world no longer holds the pointer under the
  sign-in panel. Both are in the pages, so our build gets them for free.
- **The headset menu is to be the flat menu's own picture,** 1.0 m wide,
  with hands drawn over it (`docs/plans/headset-menu.md` in NSWP). It is the
  kit's work, not the browser's, and it works in any browser that can make
  the picture. Three things in it touch BitBrowser:
  - **Your five-minute Quest check tonight is in the Quest's own browser.**
    It will say nothing about ours. One line to add to piece 2: open the
    same test page in our build.
  - **Wolvic already turns on a Chromium feature, `CanvasDrawElement`,**
    that draws a page's own elements into a canvas, which is what the menu
    picture does by other means. In our build the kit may have a second, more
    direct way. Not tried.
  - **"Hands are never under the menu" applies to the browser's own layer
    too** (piece 5).

## The decisions still to come, in one place

| When | What | Whose |
|---|---|---|
| Now | Developer mode, USB, the debugging prompt, the yes to install | Yours |
| Piece 5 | How the Airlock looks | Yours, from pictures |
| Piece 7 | The package name; keeping the signing key safe; creating the forks | Yours |
| Piece 8 | Whether to go to the Horizon Store; the Meta developer organisation | Yours |
| Piece 9 | When to start; Play Store or sideload; Apple developer account and a Mac; Windows code signing | Yours |
