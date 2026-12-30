# BitBrowser

An open, Chromium-based immersive WebXR browser. Any VR web experience runs in
it unchanged; [BitPortal](https://github.com/PR0M3TH3AN/bitportal) and worlds on
the [Nostr Spatial Web Protocol](https://github.com/PR0M3TH3AN/Nostr-Spatial-Web-Protocol--NSWP-)
are its foundational targets.

**Status (24 December 2026): test builds run on the Meta Quest 3S. There is
no public version yet.** BitBrowser is Igalia's
[Wolvic](https://github.com/Igalia/wolvic) browser (Chromium backend) with
patches to the engine and to the app ([patches/](patches/)). Built and in
testing on the headset:

- going through a door from one site's VR world to another site's without
  leaving VR, behind the browser's own Airlock;
- `window.nswp` for NSWP worlds, and windows a world opens (such as a sign-in)
  shown as panels over the running world;
- BitBrowser's own name, icon, home page and first-launch screen.

Some of these still have rough edges; [docs/TODO.md](docs/TODO.md) says which.

Being worked on: frame rate in heavy worlds
([docs/frame-rate-plan.md](docs/frame-rate-plan.md)), sign-in by holding up a
phone ([docs/qr-scan.md](docs/qr-scan.md)), and a release build signed with
BitBrowser's own key ([docs/updates.md](docs/updates.md)). Everything still to
do, one line each: [docs/TODO.md](docs/TODO.md). What stands between it and a
browser you would use: [docs/roadmap.md](docs/roadmap.md). What Meta's terms
ask of the app: [docs/meta-terms-checklist.md](docs/meta-terms-checklist.md).

From "What was checked" on, this file is the project's design record from
November 2026, kept as written.

## Test builds

**There is no public version yet.** What
[browser.bitblocks.network](https://browser.bitblocks.network/) and this
repository's [releases](https://github.com/PR0M3TH3AN/BitBrowser/releases)
offer are test builds for people who help to test. Take one from there and
from nowhere else.

- **They can fail.** [docs/releases.md](docs/releases.md) says for each build
  whether anybody has seen it start on a headset.
- **They're signed with a test key,** not with BitBrowser's own. The public
  version can't be installed over one: the test build has to be removed first,
  and what is kept only in it goes with it.
- **They contain a debug log, and it's off.** It starts only if you type the
  address of a computer on your own network into Settings › Developer options ›
  "Debug log to a laptop". From then on the addresses you visit and what pages
  write to their console go to that computer, unencrypted, and anyone on the
  same network can read them while BitBrowser is open. Clear the row and it
  stops. See [docs/debug-log.md](docs/debug-log.md).
- **Once a day they ask for a newer build** at browser.bitblocks.network. That
  request carries nothing about you, and a switch in Settings, Privacy turns it
  off ([docs/updates.md](docs/updates.md)).
- **From 2026-12-29-reports on they send reports to BitBlocks by themselves:**
  why BitBrowser last stopped, and how long pages take to load. They name only
  BitBlocks' own worlds, never another site, an address, a name or anything you
  typed. A note tells you before the first one goes, and "Share speed and crash
  reports" in Settings, Privacy turns them off. Only those with
  "noreports" in their name, made as a way back, send none.

The public version waits for a release signed with BitBrowser's own key,
published here with its source. The landing page will say when.

## Building it

You need an x86-64 Linux machine with about 160 GB free and a Meta Quest 3 or
3S in developer mode. [build/RECIPE.md](build/RECIPE.md) goes from an empty
home folder to an APK, step by step:

1. Fetch [Igalia/wolvic-chromium](https://github.com/Igalia/wolvic-chromium)
   (branch `wolvic`) and apply [patches/chromium/](patches/chromium/) with
   `git am`.
2. Build the engine (a few hours) with [build/args.gn](build/args.gn).
3. Fetch [Igalia/wolvic](https://github.com/Igalia/wolvic), apply
   [patches/wolvic/](patches/wolvic/), and build the APK with Gradle.

The exact base commits and what each patch does are in
[patches/README.md](patches/README.md). Two things this repository can't
supply: the Android SDK (you accept Google's licence) and Meta's Platform SDK,
which Meta's terms keep out of open-source trees. The recipe says where each
goes. Paths in the recipe (`~/bitbrowser-build`, the LAN addresses) are the
project's own machines; use your own.

## What it adds to an ordinary headset browser

1. **Crossings that stay in VR.** Going from one site's immersive session to
   another site's, with no flat page in between.
2. **A browser-drawn Airlock** above every world, which no world can forge.
3. **`window.nswp`**, the bridge NSWP worlds already look for
   (`portal.go()` calls `window.nswp.navigate()` when it exists).
4. **Immersion on by default.** WebXR navigation and the other immersive
   features ship enabled, not behind flags.
5. **Web pages as spatial panels.**

The design reference is `browser/spec.md` in the NSWP repo. This repo holds the
implementation.

## What must stay true

- It is an open browser. Any WebXR site works; nothing requires NSWP.
- A world is a website and never needs this browser.
- BitPortal and NSWP stay separate repos and load as ordinary websites.
- No Bitcoin in the browser (the owner, 2026-11-21). Its code and binary hold
  no wallet, Lightning, invoice, receipt, split or price logic, and no BitLogin
  or BitUnlock code. `window.nswp` has no payment call. The browser draws no
  payment screen, takes no share of a sale and names itself to no payment
  service. A payment is a web page's own pixels.
- No signer in the browser (the owner, 2026-11-21). It holds no Nostr key and
  signs nothing. Identity stays with BitLogin's web panel; the browser only
  gives it a trusted surface. This departs from NSWP `browser/spec.md`
  section 4.
- No origin is special-cased. BitPortal, BitLogin and BitUnlock get no
  built-in powers.
- The default home and any starting bookmarks are data, not code: a setting
  that changes without a new binary.
- The browser never reads, shows or stores a receipt, a price or a "paid"
  state, even passively. No "you own this" badge in its own interface.
- A world gets nothing new by default; abilities are granted per origin.
- ARM64 is the primary architecture.

## Platforms

| Platform | Base | Standing |
|---|---|---|
| Meta Quest 3 / 3S | Fork of Wolvic (Chromium backend) | First target |
| PICO, other Android headsets | Same fork | After Quest |
| Android XR | Same fork, or Chrome's WebXR | Whether a third-party browser can be immersive there is unverified |
| Steam Frame (SteamOS, ARM64) | The Android APK, or a Linux ARM64 build | Valve documents APK support; browser behaviour unverified |
| Windows / SteamVR | Chromium + OpenXR | Chromium's OpenXR works on Windows; untested by us. Same plan |
| Linux / SteamVR | Chromium + OpenXR | Upstream since Chromium 157, off by default; our engine is still 150. Planned: [docs/plans/every-platform.md](docs/plans/every-platform.md) |

**Not targets** (the owner, 2026-11-24: "No apple. No Sony"): Apple Vision
Pro, since Apple allows no other browser engine on visionOS and an app's web
view doesn't appear to run WebXR; and Sony's PlayStation VR on a PS5, since
the console runs only software Sony signs, under its own NDA tools. BitPortal
stays reachable from Safari on a Vision Pro as an ordinary website, and PS VR2
on a PC (through Sony's adapter, as a SteamVR headset) would be covered by the
Windows build; neither needs anything from this project.

## What was checked (2026-11-21)

- **Wolvic's Chromium backend is real and active.** App:
  [Igalia/wolvic](https://github.com/Igalia/wolvic) (MPL-2.0). Engine:
  [Igalia/wolvic-chromium](https://github.com/Igalia/wolvic-chromium)
  (BSD-3-Clause), branch `wolvic`, Chromium 150. Latest release
  `v1.4-chromium`, 2026-10-01. Build steps are in Wolvic's `CHROMIUM.md`.
- **`webxr-navigation-permission` is a Meta Quest Browser flag, not a Chromium
  one.** `sessiongranted` is absent from upstream Chromium and from
  wolvic-chromium, and the Immersive Web navigation proposal has been idle
  since 2022. Shipping it "enabled by default" means implementing it in our
  engine fork. This is the largest piece of engine work.
- **On a real Quest 3S, the stock browser did not carry VR between sites**
  (the owner's run of NSWP's `/xr-test/`, 2026-11-21, flag switched on).
  Guided run 36NOPX, one sample per case, Quest Browser 144.0.0.36.31
  (Chrome 144.0.7559.132), relaunched after setting the flag. Of seven
  crossings, one carried VR: a top-level door to the **same origin**, taken
  with the session still running. There `sessiongranted` fired 4 ms into the
  new page and the first VR frame came at 56 ms. Flat every time: any
  cross-origin door (two subdomains of one domain count as cross-origin),
  a same-origin door after the page ended its session, and both crossings
  inside a frame. So the mechanism exists and is fast; what BitBrowser adds is
  the same carry across origins, behind its Airlock. About 50 ms from page
  start to first frame is the number to match.
- **Seamless VR between worlds is BitBrowser's job** (the owner, 2026-11-21,
  offered workarounds in the stock browser: "Leave it to BitBrowser"). On the
  web side every world stays its own origin and nothing is built around the
  stock browser's limit.
- **Upstream has started on the lifecycle underneath it.** Chromium CL 8678613
  (merged 2026-11-05) defers a new immersive request until the previous page's
  OpenXR session has shut down. It is after M150, so it needs cherry-picking.
- **Features to enable by default in the fork:** `kOpenXR` (off outside
  Windows upstream), `kWebXRIncubations`, `kWebXRWebGPUBinding`, and the
  experimental Blink features for mesh detection, frame rate and layers.
- **Building needs things this repo cannot supply:** an x86-64 Linux host with
  100 GB or more free, and Meta's Platform SDK placed in Wolvic's
  `third_party/OVRPlatformSDK` (Igalia's copy is private). The OpenXR loader
  itself comes from Maven. The Platform SDK is used only for the Meta store
  entitlement check, so our fork can drop it for sideloaded builds.
- **The build lives outside this repo**, in `~/bitbrowser-build`
  (`depot_tools`, `chromium`, `wolvic`).
- **Wolvic's build instructions leave out three required arguments.** Its
  `CHROMIUM.md` gives the release `args.gn`, but its own
  `wolvic/REBASE-AGENTS.md` says every release build since M128 also needs
  `enable_jni_multiplexing = false`, `use_v8_context_snapshot = false` and
  `include_both_v8_snapshots = false`. Without the first the native library
  fails to link (`undefined symbol: kJniZeroHashWhole`); without the others
  pages render blank. Any build script we write must set all three.

## What BitPortal and the worlds need from a build

From the NSWP session, 2026-11-21. None of it has been tried in Wolvic; each is
a question to answer on a real headset.

- WebXR `immersive-vr`, with controllers and tracked hands as standard input
  sources.
- WebXR inside a cross-origin frame, with `allow="xr-spatial-tracking"`
  honoured two levels down. BitPortal's `/shell/` page holds each world in a
  frame and is now the default way in.
- WebGL2 and WebAssembly (one world is a Godot export of about 40 MB; whether
  it needs threads and cross-origin isolation is unchecked).
- WebRTC data channels and the microphone, Web Audio, WebSockets.
- **Passkeys with the PRF extension inside a cross-origin frame.** BitLogin's
  passkey accounts depend on it; without it, sign-in is a typed password in VR.
  Check this first.
- Partitioned third-party storage is fine.

Open with the NSWP session: what `/shell/` does inside BitBrowser, since both
would otherwise try to own the crossing. The likely answer is that it steps
aside, as it does for `?plain=1`. Not decided.

Wording to keep straight: the browser does not hand site B the session site A
had. A's session ends, the browser keeps presenting, and B is authorised to
start a new one.

## The bridge, as agreed with the NSWP session (2026-11-21)

Milestone 1 built 2026-12-03, not yet run: [docs/bridge.md](docs/bridge.md).
`window.nswp` with `can`, `navigate` and `home`, and a first browser Airlock
drawn over the running world. It can't open Nostr-address doors. The kit's
side is NSWP `packages/sdk/src/index.ts`, `portal.go`.

BitBrowser's own name, icon, home page and cyberspace room: [docs/brand.md](docs/brand.md).

Test builds can serve their log over Wi-Fi, for looking at a problem on the headset; it is off unless switched on: [docs/debug-log.md](docs/debug-log.md).

Milestone 2 built 2026-12-04, not yet run: [docs/arrival.md](docs/arrival.md).
The next page gets the arrival context (`#nswp=`) when the visitor chooses at
the Airlock's tick box. A setting picks where the box starts: spatial web
sites only (sites with a manifest, the default), every site (most seamless,
looser than NSWP-03, only by the visitor's choice), or never.

- `nswp.navigate(dest, carried)`. `dest` is
  `{ naddr?, url?, entryPoint? }`. `carried` is what the visitor takes through
  the door (`immersive`, `joined`, `mic`, `blocked`, `moving`, `form`,
  `settings`). The kit calls it with the headset session still running; when
  that ends is the browser's to manage.
- The browser loads the destination with the **arrival context in the
  fragment**, per NSWP-03. It does not build an Airlock address. Contract:
  NSWP `vectors/arrivals.json`.
- The browser's Airlock repeats the protocol's checks, implemented against
  vectors, not vendored kit code: `destinations.json`, `world-events.json`,
  `manifests.json` (the site vouching at `/.well-known/nswp.json`),
  `portals.json`. It may be stricter than BitPortal's Airlock, never looser.
- `nswp.can(name)`: "navigate", "airlock", "windows", later "panels".
  "windows" means a window a page opens at a press is shown to the visitor
  where they are, in a headset too, as a browser panel with the address drawn
  by the browser. That is how BitLogin's sign-in appears, with nothing in the
  browser knowing what BitLogin is.
- What a "windows" surface must be, from BitLogin's session (full text in NSWP
  `browser/spec.md`): a real top-level page of the opened origin with
  `window.opener` alive (no `noopener`, nothing that severs it);
  `postMessage` delivered between it and a cross-origin child frame of its
  opener, both ways; first-party storage shared with that origin's ordinary
  pages; the drawn address is the page's true origin; `window.close()` closes
  it; running script within a few seconds of the press (the page looks for
  its frame for 6 s). About 480 by 760 CSS pixels, with pointer and text
  input. Passkeys there are top-level WebAuthn with the PRF extension, so
  that is the first engine check.
- The grant to start a session with no press must cover `immersive-vr` with
  optional `local-floor` and `hand-tracking`, and must last as long as the
  world takes to load. It belongs to the arriving document, not to a timer.
  The kit asks once.
- Inside BitBrowser, BitPortal's `/shell/` steps aside. The NSWP session makes
  that change once a build can take a crossing and show a sign-in.

## Where the crossing goes in the code

Read from the source on 2026-11-21 (Chromium 150 at Wolvic's branch, Wolvic at
5e1069d). Nothing here is written or tried yet.

- **Wolvic's engine does not use Chromium's OpenXR device.** It has its own,
  `WvrDevice` in `wolvic/browser/vr/`, which hands frames to the shell through
  shared memory (`WvrApi`). So the upstream OpenXR deferral fix (CL 8678613)
  may not apply as it stands; the same race has to be checked in `WvrDevice`.
- **The shell already has a state for this.** `ExternalVR.cpp` treats a
  `navigationTransitionActive` flag as still presenting and reports
  `LinkTraversal`; `BrowserWorld::TickImmersive` then keeps the visitor in VR
  and draws its interstitial. It is left from the Gecko backend. Nothing on
  the Chromium side ever sets the flag, so today a navigation ends
  presentation and the shell drops to its flat windows.
- **The press is checked twice:** in Blink
  (`xr_system.cc`, `CheckImmersiveSessionRequestAllowed`) and in the browser
  (`vr_service_impl.cc`, `RequestSession`). A grant must pass both.
- **The channel for the event exists:** `VRServiceClient` in
  `vr_service.mojom` is how the browser already tells a page's `navigator.xr`
  about a device change. `sessiongranted` is one more method on it, one more
  event in `xr_system.idl`.
- **So the patch is, in outline:** when a frame holding the immersive session
  navigates, set `navigationTransitionActive` instead of exiting; remember a
  one-shot grant for the arriving document; fire `sessiongranted` at it; let
  its one request through both press checks; clear the flag when its first
  frame arrives, or drop to the flat windows if it never asks.
- **Windows a page opens** already become Wolvic windows that adopt the
  WebContents Chromium made (`wolvic_web_contents_delegate.cc`,
  `Session.onNewSession`), so the opener should survive. Not verified.
- **Defaults** are set in `wolvic_content_main_delegate.cc` (features) and
  `RuntimeImpl.java` (command line).

## Order of work

| | Step | Done when |
|---|---|---|
| 0 | Build Wolvic Chromium unchanged; install on a Quest 3S | BitPortal's room and one crossing work as they do in Quest Browser |
| 1 | Run NSWP's `/xr-test/` in Quest Browser (flag on) and in the Wolvic build | We know what each does at a cross-origin door |
| 2 | Implement `sessiongranted` across origins in the engine and keep the shell presenting through the navigation | The test page crosses A to B without leaving VR |
| 3 | `window.nswp.navigate()` and the browser-drawn Airlock | A crossing between two NSWP worlds is one action, no flat panel |
| 4 | Only now: the long-lived fork, default features, branding, update pipeline | A signed BitBrowser APK |
| 5 | Other platforms, each validated separately | Per the table above |

Stops if step 2 needs changes too deep to carry across Chromium releases. A
fork must ship engine security fixes for as long as it is installed, so its
patch set stays small.

## Not decided

- The names of the two fork repositories. They are created only after a
  crossing works on the headset (the owner, 2026-11-21); this repo holds the
  bridge's tests and build scripts.
- How the browser's own layer is made unmistakable (NSWP `browser/spec.md`,
  section 10).

Settled 2026-11-21: any address the visitor chooses may be the home, and being
the home grants nothing by itself. Panels, the workspace and programs are each
given to one site at the browser's own prompt, and can be taken back.

## Licence

- **BitBrowser's own files** in this repository (docs, tools, tests, the site,
  build scripts, brand files): MIT, [LICENSE](LICENSE).
- **[patches/wolvic/](patches/wolvic/)**: changes to Wolvic's files, so under
  Wolvic's licence, the [Mozilla Public License 2.0](https://www.mozilla.org/en-US/MPL/2.0/).
  New files a patch adds are MPL-2.0 too.
- **[patches/chromium/](patches/chromium/)**: changes to Chromium's files,
  under Chromium's [BSD-3-Clause licence](https://chromium.googlesource.com/chromium/src/+/main/LICENSE).
- **Others' work used in BitBrowser** (such as the hand models), with their
  licences: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). Chromium's and
  Wolvic's own third-party notices are in their repositories, linked above.
