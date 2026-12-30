# browser.bitblocks.network

BitBrowser's landing page: static HTML with a same-site usage script. The public landing page counts views at 10 and 30 visible seconds with an off switch under Privacy in the footer. The browser, updates, and downloads never run the script. Its look is the home page's
(`docs/brand.md`): the dark room, the blue floor grid, the neon door.

- Edit `index.html.in`, then run `python3 site/build.py`, which draws the floor
  grid into `index.html`. Commit both.
- The production site is browser.bitblocks.network.
- **No download on the landing page** until a public version exists: its own
  signing key, no test logging, and the licence notices and source with it.
  Until then its bright button walks into BitPortal.
- `preview.png` is the picture chats show for a link: the hero's door, 1200 by
  630, drawn from `index.html` (see "The preview picture").
- A deploy copies `index.html`, `preview.png`, `usage.js`, `vercel.json`,
  `updates/` and `test/`.

## The preview picture

Drawn from the page itself, with its words hidden, in Chrome at 1200 by 630.
Draw it again when the door changes.

## Test pages

- `test/slow-door/` is for trying the loading door on a headset. It is linked
  from nowhere and asks not to be indexed. In VR it has three doors: one to
  an address nobody answers, one to a world that takes 20 seconds to load, one
  to a world that never finishes loading. A deploy must copy `test/` too.
- `test/hangs/` is a world that stops on purpose, for trying a window of the
  browser's over it. Linked from nowhere, too. Three plates: it stops for 5
  seconds, for 20, or shows one picture a second for 15. Each begins ten
  seconds after the press.

## The dev build and its update file

- `test/index.html` offers the newest dev release, the way back from it, and
  under "First time" the newest one that has been seen starting on a headset,
  with their sizes and SHA-256. Change them together at each dev release.
  "Nobody has started this build yet" stays only while docs/releases.md says 0.
  Old links to `/#download` and `/#check` lead there.
- `updates/dev.json` is what testers' dev builds (wolvic 0040) ask once a day
  to find an update: `version`, `name`, `url` (this repository's GitHub
  release asset, nothing else is accepted), `size`, `sha256`, `built` (the
  asset's upload time) and a one-line `notes`. See
  [../docs/updates.md](../docs/updates.md).
- `vercel.json` serves `updates/` with `Cache-Control: no-store`, so a new
  release is seen at the next check.
