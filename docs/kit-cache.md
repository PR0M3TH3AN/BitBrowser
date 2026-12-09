# Downloading the kit once: a design note (2026-12-09)

Not built. This note looks at whether BitBrowser should share downloads
between worlds, and what that would cost in privacy.

## The problem

Every NSWP world loads the same kit files: three.js, the SDK, the hand
models, and so on. Worlds live on different sites. Since 2020 Chromium keys
its download cache by the top-level site as well as the file's address
(cache partitioning), so a file fetched in one world isn't reused in the
next world on another site. Every first visit to a world downloads the kit
again, even when the bytes are the same. On a Quest over Wi-Fi that's
seconds added to every arrival.

## Why the cache is split

A shared cache leaks where you've been. A page can time how fast a known
file loads: fast means it was cached, so you visited a site that uses it.
It can also store an identifier in what it caches and read it back on
another site. Splitting the cache by site closed both leaks. Any sharing
must not reopen them.

## Options

1. **Serve the kit from one place.** It doesn't help on its own: the cache is
   split by the *page's* site, not the file's, so one CDN still means one
   download per world.
2. **Share only files the kit publishes by hash.** BitBrowser keeps one
   extra, shared cache for files whose SHA-384 is on a list the kit
   publishes (`manifests.json` or a signed list), loaded with Subresource
   Integrity (`integrity="sha384-..."`). Before a file is served from the
   shared cache, its hash must match both the page's `integrity` attribute
   and the list.
   - Tracking: none can be stored. The bytes are fixed by the hash, so there's
     no room for an identifier.
   - Visit history: timing still shows "this browser has the NSWP kit". Since
     every world uses it, that says "has visited some NSWP world", which is
     close to "is using BitBrowser", which the user agent already says. It
     doesn't say which world. To keep it that way, the list must hold only
     files every world shares, never one world's own assets.
   - Cost: a new, small cache in the network service (or Wolvic's glue)
     consulted before the normal cache, for subresources with `integrity`
     whose hash is on the list. About a week, plus a review of how the list
     is fetched and trusted.
3. **Ship the kit inside BitBrowser.** The same files, bundled and served
   locally for listed hashes. It has the same privacy as option 2 and no
   first download at all, but every kit release needs a browser update, or
   falls back to the network.
4. **Prefetch the next world's kit behind the Airlock.** Covered by "Prerender
   the destination behind the Airlock" in the TODO list. It helps one world
   at a time and leaves the cache split.

## Recommendation

Option 2, once the headset numbers say the kit download is a real share of
arrival time ("Measure against the Quest's own browser" in the TODO list).
Measure first. The list format belongs to the kit (the Orchestrator) and
needs its agreement: hashes only, files every world shares only.

Meta's terms: nothing in this note sends data anywhere new. A shared list
fetched from the kit's own site is an ordinary request.
