# The test build's log, over Wi-Fi

**On its way out (2026-12-21).** Measurements, feedback and logs from headsets go through BitPulse from now on, so
don't set a laptop's address in the row below. The row and its sender are to be taken out; the builds up to
2026-12-24-inroom still have them, switched off. The rest of this page says how the log works in those.

Added 2026-12-07 at the owner's word ("ok go ahead and add the wifi log
feature. As much data as you need to figure out whats going on"), to find why
`portal.bitblocks.network/shell/` reloads without end on the headset.

APK: `~/bitbrowser-build/apks/bitbrowser-debuglog-2026-12-07.apk` (SHA-256
begins `a706a6283fd2a533`). It's brand2 plus this (Wolvic patch 0007).

## Turning it on (wolvic 0041, 2026-12-15)

Every dev build, including the testers' builds on GitHub Releases, has
Settings › Developer options › **"Debug log to a laptop"**, the first row
(wolvic 0042 gave it a short label; 0041's long one left no room to type). It's
off and empty unless the build was made with `-PbitbrowserLogTo`, which only
pre-fills it. Press Edit, type the laptop's address (`192.168.x.x:8898`; a
private address and a port) and press Save:

- the log is kept, sent to that laptop's `/push`, and served on port 8899;
- the drop page opens beside the home page;
- the laptop follows the drop page a build is downloaded from (0038);
- updates come from that laptop's `/newest.json` (0039).

The engine's own log (Chromium's stderr and the message log) is set when the
app starts, so it follows at the next launch. Clear the row and all of it
stops, what was kept is forgotten, and updates come from
browser.bitblocks.network again (0040). A build made with `-PbitbrowserNoLog`
or a release build has no row and no log. From 2026-12-21 every dev build that is
published keeps the log compiled in and off: no `-PbitbrowserNoLog`, and no
`-PbitbrowserLogTo`. The 2026-12-21-picker build was made without the log, so it can't
send one. Checked in 2026-12-24-inroom's own file on 24 December: it holds no computer's address.

**How a world is drawn** (wolvic 0116): a `route` line as a world enters VR says
whether WebXR Layers were hidden or shown when BitBrowser started. Hidden means
the base layer. Shown means the page chose, and this line can't say which.

The owner's way, since his headset's own browser won't download from the
plain-http drop page: install the dev build from browser.bitblocks.network,
then set the row to the laptop's address.

## What it keeps

**Debug (test) builds only.** `BitBrowserDebugLog.start()` and `record()` do
nothing unless `BuildConfig.DEBUG`, and nothing until an address is set in the row above. Never give anyone a
build that was made with one filled in.

- every frame's console messages (iframes too), with source and line;
- the page's navigations: start, redirect, finish. Each has its address,
  whether the page or the user started it, reload, history, same document, the
  HTTP status and the error code;
- loads that start, stop and fail; renderer crashes; frames made and removed;
  titles.

Up to 5,000 events in memory, gone when the app closes. Also the app's own
system log (logcat). Android shows an app only its own lines.

## Frame rate, load, memory and heat, per world (wolvic 0047, 2026-12-15)

While the log goes to a laptop, BitBrowser also writes how each world runs.
Nothing new leaves the headset: these lines go only where the log goes.

- **`perf`, once a second:**
  - the runtime's real frame rate (`fps`), missed frames (gaps over 1.5 display periods), the worst frame
    interval and the display period;
  - the page's own WebXR rate while it presents (`page_fps`);
  - the headset's counters, where it has them: `cpu` and `gpu` use (%), the app's CPU and GPU frame times,
    the compositor's dropped and stale frames;
  - every five seconds, Android's numbers: free memory (`avail`, and `low`), the browser process's memory
    (`pss`), the thermal status (0 none … 6 shutdown) and headroom (1.0 is where throttling starts), and
    the battery's level and temperature. The chip's own temperature isn't open to apps.
  - `cost` and `cost_max`: the sampler's own time per frame on the render thread, in µs.
- **`perfworld`, one line of JSON when the address changes or the headset stops drawing:** the visit's
  address, title and naddr (when its link has one), seconds, average fps, `fps_low1` (the worst 1 % of
  frames), missed frames, page fps, average CPU/GPU, the worst throttle levels, lowest free memory, peak
  memory, worst thermal status, highest battery temperature, and the sampler's cost.
- **On the laptop:** the collector keeps each `perfworld` in `perf.jsonl` beside the log, and the drop
  page's **Frame rate per world** link (`/perf`) shows them, newest first. It shows each world's host and
  path, never its query.
- **The headset's counters** (XR_META_performance_metrics) are asked for only when the log was on when
  BitBrowser started: turning the log on later gives the frame rate and Android's numbers at once, and the
  counters after a restart. The first `perf counters …` line lists every counter the headset offers.
- **`memory`, every 15 seconds (wolvic 0118):** each process, private/resident MB: `browser=310/471 page=280/402 gpu=95/160`.
- **`BitBrowser door: press to first frame … ms` (wolvic 0118):** from the trigger's press to the next world's first
  drawn frame, on one clock, with the part before the old page left and the part after.
- **`BitBrowser draws this world on …` (chromium 0042):** a console line as a world enters VR, with its route, size
  and samples. The one `BitBrowser gpu:` line names the renderer, which shows ANGLE's backend (chromium 0041).
- **Not yet:** a counter on screen (from the "..." menu).

## Sending it out (the Quest blocks the server)

The Quest refuses connections from other machines to an app's port, so the
server above is readable only inside the headset (`http://localhost:8899/`).
A debug build made with `-PbitbrowserLogTo=http://<computer>:8898` therefore
also **sends** its events and live system log to that computer as they happen
(Wolvic patch 0008).

That address is only where a build starts (wolvic 0038). When a test build is
downloaded from a drop page on the local network (`http://<host>:<port>/apk...`),
the browser takes that laptop as its own, and the build installed over it
keeps it. It can also be set in Settings › Developer options › Test laptop. So
a laptop that changes address only needs the next build fetched from its new
drop page. Only private-network addresses are learned, since the log carries
the addresses visited. On the computer:

```bash
python3 tools/log-collector.py ~/bitbrowser-build/logs/headset.log 8898
```

```bash
sudo ufw allow from 192.168.68.0/22 to any port 8898 proto tcp
```

Remove the rule when done:

```bash
sudo ufw delete allow from 192.168.68.0/22 to any port 8898 proto tcp
```

### Sending screenshots and notes from the headset

The collector also serves a drop page at `http://<computer>:8898/`. Open it in
any browser on the headset (BitBrowser or the Quest's own) to send a note, a
link, or screenshots and videos (the Quest keeps them in Oculus / Screenshots).
They are saved in `inbox/` next to the log, named by time, and each is noted in
the log as `drop:`, so it lines up with what the browser was doing. Opening the
page is noted too, which shows whether the headset can reach the computer at
all. No build is needed. Files up to 64 MB; the inbox is never served back.

Run with `BITBROWSER_APKS=~/bitbrowser-build/apks` and the page also links the
newest test build (`/apk`), so it can be installed straight from the headset.
Builds with "release" in the name are never served.

The computer's address is built into the APK: a new address means a new build.

## Only the main process, and less noise (wolvic 0012, 2026-12-08)

The engine's own processes run the app's start-up code too, so the first
pushing build started a second copy and every logcat line reached the
computer twice (116 MB in an evening). Now only the app's main process starts
it. Lines the headset repeats many times a second and that say nothing about a
test are left out: the runtime's telemetry, OpenXR's list of skipped
extensions and the driver refusing frame timestamps (which the engine no
longer asks for, chromium 0008). A refused secure connection now names the
site (`handshake failed with host:443`).

## Reading it inside the headset

While BitBrowser is open on the headset, from a computer on the same network:

- `http://<headset address>:8899/events`: the events above
- `http://<headset address>:8899/logcat`: the app's system log
- `http://<headset address>:8899/clear`: start both again, just before reproducing a problem

The headset's address is in its Wi-Fi settings (it was 192.168.68.51).

**Anyone on the same network can read it while the app is open, and it holds
the addresses you visit.** That is the trade the owner accepted for test
builds. Use it on a home network you trust.

**While the log is on, a build also follows whichever laptop it was last installed from**
(wolvic 0038). Downloading `/apk` or `/apk/bitbrowser-*.apk` from a
private-network address (http, 192.168.x.x, 10.x, 172.16–31.x) makes that
address the test laptop: the log is sent there from then on. So someone on the
same network who gets the visitor to download a test build from their machine
would receive the log. Test builds only, the same home-network trade as above;
the address is shown, and can be set back, in Settings › Developer options ›
Test laptop. Release builds have no log and no laptop.

## Not covered

The Java side sees navigations of the page itself, not of its frames. Frames
show up only as frames made and removed, and through their console messages.

## What it found (2026-12-08): the /shell/ loop

The page asked for `media.mojom.OnDeviceSpeechRecognition` (the Web Speech
API's "can recognition run on this device?"). Wolvic's engine had no binder for
it. Chromium treats that as a bad message and kills the renderer:

    Terminating render process for bad Mojo message: Received bad user message:
    No binder found for interface media.mojom.OnDeviceSpeechRecognition

Wolvic then reloaded the page, which asked again: a renderer death and reload
about every 0.8 s. Meta's browser has the binder, so the page worked there.

- **Fix (chromium 0004):** BitBrowser answers that on-device recognition is
  unavailable and can't be installed.
- **Guard (wolvic 0008):** a page whose renderer stops 3 times in 15 s isn't
  reloaded again. A short page says so.

APK `~/bitbrowser-build/apks/bitbrowser-speechfix-2026-12-08.apk` (SHA-256 begins
`81deff533fefc4ab`). **Confirmed on the headset 2026-12-08:** `/shell/` loads once and no renderer is killed.

## A build for other people (2026-12-09)

The test log is in debug builds only. It keeps events, and with
`-PbitbrowserLogTo` it sends them, with every address visited, to a computer
on the home network. A build for anyone else is the **release** build type,
where the log does nothing at all (`BitBrowserDebugLog.enabled()` is
`BuildConfig.DEBUG`):

    JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64 sh heavy-build.sh \
      ./gradlew assembleOculusvrArm64ChromiumGenericRelease -q

Until the owner decides where BitBrowser's own signing key lives, it's signed
with the debug key: `useDebugSigningOnRelease=true` in Wolvic's
`user.properties` (git-ignored). It has the same package name
(`network.bitblocks.bitbrowser`) and key as the test build, so it installs over
it and keeps the visitor's data. Check it before giving it out: the APK must
not contain the collector's address (checked for the first one, 2026-12-09:
`apks/bitbrowser-stay-in-vr-release-2026-12-09.apk`, none found).
