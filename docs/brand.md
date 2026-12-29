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
| Home page | `https://wolvic.com/start` | Built in: the dark room, the neon door, one search bar |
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

- **One search bar.** An address (`example.com`, `https://…`) opens at once.
  Anything else is searched with **the search engine chosen in Settings**,
  through the door: it grows and flashes, then the results open.
- **Cyberspace is the default search engine** (since 2026-12-08, at the owner's
  word: "lets try to position cyberspace as a neutral search"). Cyberspace is
  BitPortal's search of WebXR worlds,
  `https://portal.bitblocks.network/walk/cyberspace/#q=…`. It is listed in
  Settings, Privacy, Search engine beside DuckDuckGo, Google, Brave and the
  rest, and the visitor can pick any of them, as in Chrome or Brave. The
  address bar uses the same choice. The browser writes the choice to
  `search.js` beside the home page (Wolvic patch 0009).
- **The door with nothing typed** leads where Settings, Display, "Home page
  door leads to" says (Cyberspace unless changed), whatever the search engine
  (since 2026-12-14, [place.md](place.md)). Enter or Search with nothing
  typed waits for words.
- **BitPortal doesn't read `#q=` yet** (NSWP backlog item 414), so a
  Cyberspace search opens its front page without the words applied.
- **Why this is neutral:** a browser maker's own search as the changeable
  default is ordinary (Chrome and Google, Brave and Brave Search). What keeps
  it so: the visitor can change it, Cyberspace lists other makers' worlds, and
  anything bought is bought on the site itself, under its own address
  ([meta-terms-checklist.md](meta-terms-checklist.md)).
- Search and saved or recent worlds use the visible window size. A second row
  of shortcuts takes its space from the door illustration. The lower margin
  keeps the buttons clear of the address bar. The tab strip supplies the name.
  Only the artwork retains the 1440×900 coordinate system (Wolvic 0108).
- **Controls (2026-12-21, wolvic 0119):** the room and door are this page's
  own; the search bar, its button and the place buttons wear the browser's
  controls ([design.md](design.md)). The app puts its Ubuntu font beside the
  page as `ubuntu.ttf`.
  The packaged page and `brand/home/index.html` must match.
- To test locally, set `NSWP` to a checkout with Playwright and optionally
  `CHROME` to a local Chrome executable. Run `node tests/window/home.mjs`
  from this repository, optionally passing the HTML extracted from the APK.
  The trial uses sample shortcuts and intercepts all web destinations.

## A clean launch (2026-12-08)

At the owner's word ("Can we make the launch environment simpler and cleaner?
And easier to get into our cyberspace VR env?"), choosing "Clean home, door
into VR":

- **One curved panel.** The window is curved by default (Wolvic's own curve;
  Settings, Display changes it).
- **No toolbar strip.** The strip of buttons under the window (settings,
  bookmarks, downloads, tabs, private mode, new window) is hidden. The **☰**
  menu on the address bar has **Settings** and **Show toolbar** (remembered;
  **Hide toolbar** puts it away again).
- **The door goes straight into VR.** Pressing the home page's door (or
  searching, with Cyberspace as the engine) opens Cyberspace **in VR, with no
  second "Enter VR" press**. The press on the door counts as the press on Enter
  VR, as at a door between worlds (chromium patch 0005). Only from the home
  page, only your own press, only into Cyberspace. The shell's waiting screen
  shows while it loads.

- **It starts on the home page** (wolvic 0011). The tabs from last time are
  kept in the tab list; an open home page tab is reused.

APK `~/bitbrowser-build/apks/bitbrowser-clean-launch-2026-12-08.apk` (SHA-256
begins `e6e7cc9a2ab97d30`), with everything before it. **Not yet tried on the
headset.**

## Loading a world, and the user agent (wolvic 0012, 2026-12-08)

While a world loads in VR the browser shows the neon door of the icon and home
page, its glow breathing and bright bits rising through it. It replaces
Wolvic's orange hexagons (`res/drawable/webxr_spinner.xml`, an animated
vector). Sites now see `BitBrowser/<version> Wolvic/<version>` in the user
agent; Wolvic's token stays for the sites that look for it to know a headset
browser is visiting. Since wolvic 0256 the text ends in the headset's model, for
example `(Quest 3S)`; a model other than Quest 3S, 3, Pro and 2 isn't named, and
the desktop version of a site is asked for without it.

**For people:** Websites can see which Quest you use, as they can in the Quest's
own browser. When you ask for a site's desktop version, the name is left out.

**Known limit:** a few sites are always shown in their desktop version. BitBrowser
only switches once such a site has answered, so its first request is still a
headset's, with the name.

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
