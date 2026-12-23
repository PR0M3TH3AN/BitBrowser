# `window.nswp` and the browser's Airlock: milestone 1

Started 2026-12-03 at the owner's word ("Yes, start it"). **Built on
2026-12-03; not yet run on a headset.** Everything below says what the code
is meant to do.

APK: `~/bitbrowser-build/apks/bitbrowser-bridge-m1-2026-12-03.apk` (SHA-256
begins `4e6c207183071d46`). It also carries the crossing, the trusted panel
and WebXR incubations. Engine commit `39dfb76107`, Wolvic `c0a2962`, both on the local `bitbrowser` branches.

The contract is NSWP `browser/spec.md`, section 4. The kit's side is
`portal.go()` in NSWP `packages/sdk/src/index.ts`: when `window.nswp.navigate`
exists, the kit calls it with the headset session still running and does
nothing else. So this is the piece that lets a kit world's doors use the
crossing.

## What milestone 1 does

**In every secure page's top-level frame,** the engine puts `window.nswp`:

| Call | What it does here |
|---|---|
| `nswp.can(name)` | `true` for `"navigate"`, `"airlock"`, `"windows"` (a window the page opens at a press is shown over the running world, chromium 0016) and `"showArrival"`; `false` for everything else, `"panels"` and anything about payments included |
| `nswp.navigate(destination, carried)` | Sends `destination` (`{url}` or `{naddr}`) to the browser. **`carried` is not sent:** it stays in the page |
| `nswp.navigate(destination, carried, card)` | The door's card (chromium 0037, wolvic 0084): `{title, summary?, image?, logo?, announcement?}`, shown in the Airlock as the page's words ("As <host> describes it"); a title of 1–60 characters or no card, summary cut to 280, plain text; pictures https with a sha256, fetched only while the Airlock shows, at most 2 MB (image) or 256 KB (logo), shown only if they match. The announcement (kind 37300) counts only when NSWP-01's four "Verified" rules hold against the destination's own `/.well-known/nswp.json`: then "As <host> describes itself", with no badge for any key. A card over 16 KiB loses its announcement |
| `nswp.home()` | Asks for the visitor's home page (Wolvic's homepage setting) |
| `nswp.showArrival()` | A page between two worlds (an airlock) asks to be shown in VR now; see below (chromium 0026) |

**BitAgents from a world's own button:** at the press, if `nswp.can("windows")` is true,
`window.open("https://portal.bitblocks.network/agents/", "_blank", "noopener")`. The world gets `null` back, so it holds
nothing of that page. Up to wolvic 0155 the visitor sees the small page panel. By the code, someone already signed in
stays signed in there, typing works, and so does a voice message in the page. Signing in anew does not: its window is
made but not shown. Nor does the microphone on the keyboard: its box isn't drawn there. Until then, the row can also say
"Menu on your left controller, then Agents", which opens the full panel. From wolvic 0156 the browser knows the
address and shows its own full BitAgents panel. Not tried on a headset.

Not in frames, not in pages over plain http, not in fenced frames.

**If the visitor goes back while the next site hasn't answered,** the promise
settles `false`, as when they stay (wolvic 0123; [crossing.md](crossing.md)).

**After `nswp.navigate`, the browser takes it from there:**

1. **Only at the visitor's press.** A call is ignored unless the page is the
   one being shown and the visitor has just pressed something (a trigger
   press in VR counts). A page can't throw an Airlock at someone.
2. **The destination is checked** in the browser, with the same rules and
   the same examples as NSWP's own Airlock (`vectors/destinations.json`):
   https only, no name or password in the address, the registrable domain
   found with the public suffix list including its private part (so
   `someone.github.io` is its own site), and warnings for an unknown suffix,
   a raw IP address, a raw non-Latin name, and an unusual port. No kit code
   is used.
3. **The browser's Airlock appears.** In VR, it is drawn by the browser over
   the running world, in front of the visitor, the way the trusted panel is
   ([trusted-panel.md](trusted-panel.md)): the world keeps drawing beneath
   and the controllers point at the Airlock, not the world. It shows the
   address, with whose site it is in bold, any warnings, and which page
   asked. On a flat screen it is Wolvic's ordinary confirm box.
4. **Continue** loads the address in the same tab, as the visitor's own
   press. That is what the crossing needs to carry VR into the next page
   ([crossing.md](crossing.md)): the next page gets `sessiongranted` and
   starts in VR with no further press. **Stay here**, or the left Menu
   button, closes the Airlock and the world goes on.
5. A door the browser can't open (refused by the checks, or a Nostr
   address) gets an Airlock that says why, with only Stay here.

### `nswp.showArrival()`: "show me now" for a page between two worlds (chromium 0026, 2026-12-15)

A page that arrives through a crossing in VR (a door, `nswp.navigate`, or any
navigation of a page holding VR) and **needs the visitor** — an airlock, a
question, a "Continue" — calls this to be shown at once, in VR, instead of
after BitBrowser's 3-second wait.

```js
if (window.nswp?.can?.("showArrival")) {
  const shown = await nswp.showArrival(); // true: you're on screen in VR now
}
```

- **Name and place:** `window.nswp.showArrival`, beside `navigate` and `home`.
  `nswp.can("showArrival")` is `true` in browsers that have it.
- **Shape:** no arguments. Returns a `Promise<boolean>`:
  - `true`: this page arrived through a crossing in VR and holds its unused
    grant; it is now shown as the browser's panel in VR (or already was).
    BitBrowser **doesn't give up on it** (no 15-second drop to the flat
    window): the visitor reads and presses, and the left Menu button leaves
    VR as always.
  - `false`: it didn't arrive that way, it already took VR, or it isn't the
    page being shown. Nothing changes.
- **No press needed,** and it never shows anything that wasn't already
  waiting for the visitor; the page still has to ask for VR
  (`requestSession("immersive-vr")`) to go on in VR, and that goes straight in
  with no press, as any arrival's first request does.
- **An older BitBrowser** (before chromium 0026), or any browser without it:
  `nswp.showArrival` is undefined and `nswp.can("showArrival")` is `false`.
  Call nothing: the page is shown after the 3-second wait, as before (in the
  flat window in those builds).
- **A world should not call it.** A world asks for VR first thing on arrival
  instead (`sessiongranted`, or `requestSession` straight away), before its
  heavy loading, so the visitor never waits outside it.

### `nswp.meter(line)`: the kit meter's summary of a visit, for the test log (chromium 0027, wolvic 0055, 2026-12-15)

- **Offered only while BitBrowser's test log is on.** That means a test build (`BITBROWSER_TEST_LOG`) with a laptop set in Developer options; the orchestrator's decision. Then `nswp.can("meter")` is `true` and `nswp.meter` is a function.
  - Otherwise `can("meter")` is `false`, `nswp.meter` is undefined, and the kit never meters an ordinary visitor's page.
  - The app tells the engine as each tab is made, and only pages in renderers started after that see it. After switching the log on, open a new tab or restart.
- **The kit** (NSWP `@nswp/core`, branch `perf-meter-to-bitbrowser`) then meters every visit with nothing on screen. On `pagehide`, or when hidden, it calls `nswp.meter(line)` once.
  - `line` is one JSON string, format `nswp-meter-visit/1`, at most 60,000 bytes.
  - Nothing is answered.
- **Its own pipe** (`NswpMeter`): bound when each secure top-level document begins, and held by the browser apart from the document. A line sent from a leaving page's `pagehide` still arrives after the next page commits.
- **The browser checks each line again:**
  - it must be JSON, a dict, with that format;
  - at most 32 lines a page, of at most 64 KiB each;
  - it's written again as one line of JSON, nothing of the page's text kept as it was.
  - It goes to the test log as `perfmeter {…}`, beside the visit's `perfworld`. The drop page keeps each one in `logs/perfmeter.jsonl` too, with its session's file name.

### `nswp.scanCode()`: the headset reads the phone's QR code, for BitLogin's headset page (chromium 0029, wolvic 0057, 2026-12-15)

- **Only on BitLogin's sign-in pages:** the top-level document of `https://bitlogin.network` or `https://login.bitportal.network`, at a path starting `/headset/` or `/connect/` (`/connect/` from chromium 0030 and wolvic 0058, BitLogin's PR 195). Everywhere else, frames of that page included, `nswp.scanCode` is `undefined`. Test with `typeof window.nswp?.scanCode === "function"`; `nswp.can` doesn't list it.
- **The call:** `await nswp.scanCode()` from the visitor's press. It resolves with the code's text (at most 4096 characters), or `null`: cancelled with Back, no code in 60 s, the camera refused, the page left, or a newer scan replaced it. Never an image, never an event or a message.
- **Checked three times:** in the renderer (the function is defined only there), in the browser process (the committed address, the page being shown, the press) and in the app before the camera opens.
- **The camera** is asked about the first time a scan is asked for. A no is kept, and later scans answer `null` at once, until Settings, Privacy, Forget answers.
- **The decoder** is ZXing's Java core, on the headset (wolvic 0061, [docs/qr-scan.md](qr-scan.md)). BitLogin's page should offer its typed code whenever the scan answers `null`.

### `nswp.gpuTime(seconds)`: how hard the headset works, for our own speed tests (chromium 0044, wolvic 0122, 2026-12-21)

Only on the addresses listed in the engine, in VR. It resolves with a few seconds' figures, or `null`. See [docs/gpu-time.md](gpu-time.md).

## Not in milestone 1

- **No arrival context.** The next page gets a plain visit: nothing the
  visitor carries (headset, room, how they move, settings) is passed on.
  That is stricter than the spec, not looser. The VR itself still carries,
  through `sessiongranted`. **Milestone 2 adds this, at the visitor's
  choice: [arrival.md](arrival.md).**
- **Nostr addresses (`naddr`) can't be opened.** Finding one needs relays,
  which the browser doesn't talk to. The Airlock says so and the visitor
  stays where they are. Kit worlds whose doors name only an `naddr` will
  stop at that Airlock in BitBrowser; doors with a `url` work.
- **No check of a world's announcement or the site vouching for it**
  (`world-events.json`, `manifests.json`). The Airlock shows the address,
  not whether the site vouches for the world.
- **No chamber, no designed look.** The Airlock is Wolvic's own dialog,
  drawn over the world. How it should look is the owner's decision, from
  pictures (roadmap piece 5).
- **No countdown for a world approved before.** Every door is one press on
  Continue.

## Where the code is

| Part | Where |
|---|---|
| The interface between page and browser | `wolvic/bitbrowser/nswp.mojom` (engine) |
| `window.nswp` in the page | `wolvic/renderer/bitbrowser_nswp_bridge.{h,cc}` (engine) |
| The press check and the hand-off | `wolvic/bitbrowser/nswp_host.{h,cc}` (engine) |
| The destination check | `wolvic/bitbrowser/nswp_destination.{h,cc}` (engine) |
| Engine to app | `OnNswpNavigate` in `wolvic_web_contents_delegate.{h,cc}` and `WolvicWebContentsDelegate.java` (engine) |
| Loading as the visitor's press | `TabWebContentsDelegate.java` (app) |
| The Airlock | `ui/widgets/AirlockWidget.java`, `NswpDoor.java`, strings (app) |
| Routing | `WSession.java`, `Session.java`, `WindowWidget.java`, `WidgetManagerDelegate.java`, `VRBrowserActivity.java` (app) |

Engine changes are in the engine patch, app changes in the Wolvic patches
(`patches/`).

## Trying it

`tests/nswp/index.html` and `arrived.html`, served together over https:

- the top of the page says what `nswp.can()` answers;
- in VR, the **right trigger** asks for a door to `arrived.html`: the
  Airlock should appear over the blue room. Continue, and `arrived.html`
  should start in VR by itself (an orange room), with `sessiongranted` in
  its log;
- the **left trigger** asks for a plain-http door, which must be refused;
- a **grip** asks for a Nostr-address door, which this version says it
  can't open;
- the left **Menu** button is Stay here.

**What to note:** whether the Airlock is readable and placed well; whether
the room keeps drawing behind it; whether the controllers point at it;
how long from Continue to the orange room; anything Wolvic's flat interface
does on the way.

## Known unknowns

- Whether a trigger press in VR counts as the visitor's press by the time
  the browser sees the request. It should (Chromium's XR select events give
  user activation, and the crossing relies on the same thing), but it is
  the first thing to check if nothing appears.
- Whether loading from the Airlock really carries VR: the crossing was
  written for a page's own navigation, and this is the browser's, marked as
  the visitor's press. It goes through the same check.
- Placement and readability, as for the panel.
