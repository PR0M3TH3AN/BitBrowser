# browser.bitblocks.network

BitBrowser's landing page: static HTML with a same-site usage script. The public landing page counts views at 10 and 30 visible seconds with an off switch under Privacy in the footer. The browser, updates, and downloads never run the script. Its look is the home page's
(`docs/brand.md`): the dark room, the blue floor grid, the neon door.

- Edit `index.html.in`, then run `python3 site/build.py`, which draws the floor
  grid into `index.html`. Commit both.
- The production site is browser.bitblocks.network.
- **No download link** until a public build exists: its own signing key, no
  test logging, BitBrowser's own first-launch screens, and the licence notices
  and source with it (NSWP `docs/backlog/bitbrowser-landing.md`).
- When the download comes, BitBrowser's changes must be published with it:
  this repository is private today.

## Test pages

- `test/slow-door/` is for trying the loading door on a headset. It is linked
  from nowhere and asks not to be indexed. In VR it has three doors: one to
  an address nobody answers, one to a world that takes 20 seconds to load, one
  to a world that never finishes loading. A deploy must copy `test/` too.

## The dev build and its update file

- The Download section links the newest dev release's APK, with its size and
  SHA-256. Change all three together at each dev release.
- `updates/dev.json` is what testers' dev builds (wolvic 0040) ask once a day
  to find an update: `version`, `name`, `url` (this repository's GitHub
  release asset, nothing else is accepted), `size`, `sha256`, `built` (the
  asset's upload time) and a one-line `notes`. See
  [../docs/updates.md](../docs/updates.md).
- `vercel.json` serves `updates/` with `Cache-Control: no-store`, so a new
  release is seen at the next check.
