# BitBrowser's look: name, icon, home page and the cyberspace room

Built 2026-12-04 at the owner's word ("yes lets do all of those things next
before i test anything"), from the mockups on the "BitBrowser Brand & Home"
design canvas. **Not yet seen on a headset.**

APK: `~/bitbrowser-build/apks/bitbrowser-brand-2026-12-04.apk` (SHA-256 begins
`82f2d2c4e6a944a9`). It has everything so far: the crossing, the trusted panel,
WebXR incubations, bridge milestones 1 and 2, and this. Wolvic `7a7a2dc`,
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
- **The door, or Search Cyberspace:** the door grows and flashes, and you are in
  Cyberspace: a cyan grid above and below, "Worlds for “what you typed”", and
  doors. **The doors are placeholders, marked "coming soon".** There is no
  listing of worlds to search yet. Hooking up a real one (NSWP world
  announcements from relays, or a BitPortal listing) is its own piece of work.
- **Back to the room** goes back.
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
