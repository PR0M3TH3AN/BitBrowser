# Bringing your settings through a door: bridge milestone 2

Started 2026-12-04 at the owner's word: "yes start m2 and have a fallback
where users can choose to share everything to make their experience more
seamless. the user should be able to choose." **Not yet run on a headset.**
Everything below says what the code is meant to do.

APK: `~/bitbrowser-build/apks/bitbrowser-bridge-m2-2026-12-04.apk` (SHA-256
begins `84160141893ed714`). It has everything so far: the crossing, the
trusted panel, WebXR incubations, milestone 1 and this. Engine commit
`8daf4ce7e2`, Wolvic `22495e6`, both on the local `bitbrowser` branches.

Milestone 1 ([bridge.md](bridge.md)) carried the headset session through a
door and nothing else: the next page got a plain visit. Milestone 2 hands
the next page what the visitor carries, when the visitor chooses to.

## What goes through

The world you leave says what you carry, as the second argument of
`nswp.navigate(destination, carried)`. The kit already does this. The
browser keeps only what an arrival may hold
([NSWP-03](https://github.com/PR0M3TH3AN/Nostr-Spatial-Web-Protocol--NSWP-/blob/main/protocol/03-arrival.md)),
each part only when its value is the right kind:

| Part | Kept when |
|---|---|
| `settings` | Only the names the kit knows (sound, text size, turning, which hand, view narrowing, pinned tabs and items, and the rest of `settings.ts`). `filesAnywhere` only as `false` |
| `moving` | `"intense"`. `"casual"` means nothing to say |
| `form` | `"touch"` or `"desk"` |
| `joined`, `mic` | `true`. The microphone only together with `joined` |
| `blocked` | Up to 64 keys. A list with anything else in it is dropped whole |

Everything else the page put in is dropped. The cleaning is done in the
browser process (`nswp_carried.cc`), not in the page.

The browser then adds what is its own to say:

- `v`, the arrival format;
- `immersive: true` when you leave from a headset session. This comes from
  the browser, never from the page.

It all goes on the next address as `#nswp=`, base64url JSON, the way NSWP
worlds already read it. A fragment is never sent to the site's server, and
the kit removes it from the address as soon as it has read it. Any `nswp=`
the page put in the address itself is removed first: the arrival is the
browser's to write.

## Who decides: you, at each door

**At the Airlock.** Under the address there is a tick box, "Bring my settings
to this place", with a line saying what it brings, for example "that you're
in a headset, your settings, how you move". Ticked, the next page gets the
arrival; unticked, a plain visit. The tick decides this trip only.

**In Settings, Privacy: "Bring my settings from world to world."** This sets
where the box starts:

| Choice | The box starts | |
|---|---|---|
| **Spatial web sites only** (the default) | Ticked only for a site with a manifest, `https://<site>/.well-known/nswp.json` | What NSWP-03 asks: "Only a site with a manifest gets one" |
| **Every site (most seamless)** | Ticked for every site | The fallback you asked for. Smoothest, and any site you go to can read what you carry. **Looser than NSWP-03**, so it is never the default and only ever your choice |
| **Never** | Unticked | Every visit is plain unless you tick it at a door |

You can tick or untick the box at any door, whichever you chose.

**How the manifest is checked** (spatial web sites only): when the Airlock
opens, the browser asks for the site's `/.well-known/nswp.json`. It follows no
redirects, sends no cookies, waits at most 3 seconds and reads at most 64 KiB.
A JSON object whose `schema` begins `nswp/manifest/` counts. The box stays
unticked while the browser checks. If you press Continue before the answer
comes back, the visit is plain. Once you touch the box, the answer changes
nothing. The check tells that site someone is looking at a door to it before
they choose. The other two choices make no check at all.

**On a flat screen** the Airlock is Wolvic's confirm box with the same tick
box, and it always starts unticked.

**Going home** (`nswp.home()`) never shares anything.

## Settings the browser keeps itself (wolvic 0014, next build)

In Settings, Controllers, three choices are kept by BitBrowser and sent
by the browser itself in every arrival you choose to share: **how far one
turn goes** (`turn`: 30, 45 or 90 degrees), **which hand's stick moves
you** (`hand`), and **whether the view narrows while moving** (`narrow`).
Each starts as "Each world's own", which sends nothing. When set, it wins
over whatever the world you leave says, so no world can change it on the
way. They go only where your settings go (the tick box at each door).

## Not yet

- **Seated or standing.** The kit has no setting for it yet, so the
  browser can't send it.
- **Per-site memory.** The box doesn't remember a choice for a site.
- **The vouching check** (`manifests.json` publishers and a world's
  announcement), `naddr` doors, the designed look: as in milestone 1.

## Where the code is

| Part | Where |
|---|---|
| `carried` sent from the page | `wolvic/renderer/bitbrowser_nswp_bridge.cc` (engine) |
| Interface | `wolvic/bitbrowser/nswp.mojom`: `Navigate(destination_json, carried_json)` |
| Cleaning | `wolvic/bitbrowser/nswp_carried.{h,cc}` (engine), called from `nswp_host.cc` |
| Engine to app | `OnNswpNavigate(..., carried)` and `WolvicWebContentsDelegate.onNswpNavigate` |
| Writing the arrival, the manifest check | `browser/api/NswpArrival.java` (app) |
| The door | `browser/api/NswpDoor.java`: `carried`, `canShare`, `proceed(share, immersive)` |
| The tick box | `ui/widgets/AirlockWidget.java`; on a flat screen, `WindowWidget.onNswpNavigate` |
| The setting | `SettingsStore.getBitBrowserShare`, `PrivacyOptionsView`, `options_privacy.xml` |

## Trying it

`tests/nswp/`, as in milestone 1. Each door now hands over a `carried` that
includes things that must not travel: a `secret` field, an unknown `wrist`
value and `filesAnywhere: true`. `arrived.html` shows what reached it, under
"What arrived", or says "a plain visit".

- **Ticked:** you should see `v`, `immersive: true`, `moving`, `form`,
  `joined`, `mic`, `blocked`, and settings with only `text`, `hand`, `narrow`
  and `pins`. No `secret`, `wrist` or `filesAnywhere`.
- **Unticked:** "a plain visit".
- **Spatial web sites only:** the box starts ticked only where the test site
  serves `/.well-known/nswp.json` at its root. `tests/nswp/manifest-example.json`
  is the smallest file that counts.
