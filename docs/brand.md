# BitBrowser's look: name, icon, home page and the cyberspace room

Built 2026-12-04 at the owner's word ("yes lets do all of those things next
before i test anything"), from the mockups on the "BitBrowser Brand & Home"
design canvas. **Not yet seen on a headset.**

APK: `~/bitbrowser-build/apks/bitbrowser-brand2-2026-12-07.apk` (SHA-256 begins
`5ac0a8e6ead234bd`). It has everything so far: the crossing, the trusted panel,
WebXR incubations, bridge milestones 1 and 2, and this. Wolvic patches 0005 and 0006,
engine `8daf4ce7e2`.

## What changed in the app

| | Before | Now |
|---|---|---|
| Name on the Quest | Wolvic Chromium (Dev) | **BitBrowser**, debug builds included |
| Package | `com.igalia.wolvic` | **`network.bitblocks.bitbrowser`**, so it installs beside Wolvic, store copy or not, and keeps its own settings |
| App icon | Wolvic's | The neon door on the blue grid: rounded square, circle and adaptive versions at every density |
| Home page | `https://wolvic.com/start` | Built in: the dark room, the neon door, a search bar, **Go** and **Search Cyberspace** |
| Environment (Quest) | Wolvic 1.0 (cyberpunk city) | **Cyberspace**: the dark room with a fading blue grid and the door straight ahead. Listed first in Settings, Environment; the others are still there |

The code's own package stays `com.igalia.wolvic`. Only the installed name
changes.

## The home page

`brand/home/index.html`, copied into the app as `assets/bitbrowser/home/`.
The engine can't open an app's built-in files, so `BitBrowserHome` copies them
at start (again only after an update) to the app's own storage, and the home
page address points there:
`file:///data/user/0/network.bitblocks.bitbrowser/files/bitbrowser/home/index.html`.
It needs no network and loads no fonts or scripts from anywhere.

- **Go**, or Enter: an address (`example.com`, `https://…`) opens it; anything
  else is a web search on DuckDuckGo.
- **The door, or Search Cyberspace:** the door grows and flashes, then BitBrowser
  opens BitPortal's Cyberspace, `https://portal.bitblocks.network/walk/cyberspace/`,
  where every announced world is a door and there is a search. What you typed
  goes along as `#q=…` in the address. **BitPortal doesn't read it yet**, so you
  type the search again there. (Changed 2026-12-07 at the owner's word; the
  first version showed placeholder doors.)
- The page scales the 1440×900 design to fit whatever size the window is.

## The cyberspace room

`brand/make_cyberspace.py` draws the six 1024 px cube faces Wolvic reads
(`posx_srgb.png` …), on Quest builds only (`app/src/oculusvr/assets/cubemap/cyberspace/`):

- the floor grid: 1 m squares at 1.6 m eye height, fading out with distance;
- the door: 4 m ahead, 1.2 m wide and 2.4 m tall, with its light on the floor.

**Which way is ahead is a guess to check on the headset.** Wolvic's own cyberpunk
room puts its centrepiece on `posx`, so the door is there. If it turns up
behind you or upside down, the fix is one line in the script.

Other platforms (PICO and the rest) keep Wolvic's room by default until they
get compressed versions of the faces.

## The launch logo

`brand/make_logo.py`: the neon door with "BitBrowser" under it, on a
transparent 1024×670 image, replacing Wolvic's `assets/logo.png` (the logo
shown while the app starts). Added 2026-12-07.

## The icon

`brand/make_icon.py` draws the mockup's icon and writes every launcher size.
The adaptive version shows the door with the grid carrying on around it, since
launchers crop the middle of it. The background is `#04060b`.

## Remaking them

```bash
python3 brand/make_icon.py ~/bitbrowser-build/wolvic/app/src/main/res
```

```bash
python3 brand/make_cyberspace.py ~/bitbrowser-build/wolvic/app/src/oculusvr/assets/cubemap/cyberspace
```

```bash
cp brand/home/index.html ~/bitbrowser-build/wolvic/app/src/main/assets/bitbrowser/home/
```

Both scripts need Python 3 with numpy and Pillow.

## What to check on the headset

- The name and icon in the app library (sideloaded apps are under "Unknown
  sources").
- The home page: is it readable in the window, does the door animation run,
  do Go and Search Cyberspace work.
- The room: is the door ahead of you, the right way up, and do the seams
  between faces line up.

## First run on the headset (2026-12-07)

The owner sideloaded the first branded APK through wormhole.app.

- **It installs and runs.** It shows under Unknown Sources, found by searching.
- **No icon was shown** for it in the library.
- **The launch logo was still Wolvic's.** Fixed in Wolvic patch 0006.
- **"Enter Cyberspace" didn't lead into Cyberspace.** Now it opens BitPortal's.
- **`portal.bitblocks.network/shell/` loaded without end.** It loads in a desktop
  browser, so the cause is in BitBrowser. Found 2026-12-08 with the test build's
  log: a renderer killed over speech recognition, then reloaded without end.
  See [debug-log.md](debug-log.md).
