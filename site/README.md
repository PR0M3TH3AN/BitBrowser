# browser.bitblocks.network

BitBrowser's landing page: one static file, `index.html`, with no fonts,
scripts or images loaded from anywhere. Its look is the home page's
(`docs/brand.md`): the dark room, the blue floor grid, the neon door.

- Edit `index.html.in`, then run `python3 site/build.py`, which draws the floor
  grid into `index.html`. Commit both.
- **Not live.** The address needs a DNS record under bitblocks.network, and
  putting it live is the owner's word.
- **No download link** until a public build exists: its own signing key, no
  test logging, BitBrowser's own first-launch screens, and the licence notices
  and source with it (NSWP `docs/backlog/bitbrowser-landing.md`).
- When the download comes, BitBrowser's changes must be published with it:
  this repository is private today.
