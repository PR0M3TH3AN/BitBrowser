# The test build's log, over Wi-Fi

Added 2026-12-07 at the owner's word ("ok go ahead and add the wifi log
feature. As much data as you need to figure out whats going on"), to find why
`portal.bitblocks.network/shell/` reloads without end on the headset.

APK: `~/bitbrowser-build/apks/bitbrowser-debuglog-2026-12-07.apk` (SHA-256
begins `a706a6283fd2a533`). It's brand2 plus this (Wolvic patch 0007).

## What it keeps

**Debug (test) builds only.** `BitBrowserDebugLog.start()` and `record()` do
nothing unless `BuildConfig.DEBUG`. Never give a debug build to anyone else.

- every frame's console messages (iframes too), with source and line;
- the page's navigations: start, redirect, finish. Each has its address,
  whether the page or the user started it, reload, history, same document, the
  HTTP status and the error code;
- loads that start, stop and fail; renderer crashes; frames made and removed;
  titles.

Up to 5,000 events in memory, gone when the app closes. Also the app's own
system log (logcat). Android shows an app only its own lines.

## Reading it

While BitBrowser is open on the headset, from a computer on the same network:

- `http://<headset address>:8899/events`: the events above
- `http://<headset address>:8899/logcat`: the app's system log
- `http://<headset address>:8899/clear`: start both again, just before reproducing a problem

The headset's address is in its Wi-Fi settings (it was 192.168.68.51).

**Anyone on the same network can read it while the app is open, and it holds
the addresses you visit.** That is the trade the owner accepted for test
builds. Use it on a home network you trust.

## Not covered

The Java side sees navigations of the page itself, not of its frames. Frames
show up only as frames made and removed, and through their console messages.
