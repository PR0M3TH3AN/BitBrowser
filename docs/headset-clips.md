# Headset clips: from the Quest to the laptop

Short clips from the headset reach the laptop's drop page, so a fault can be seen and heard, not only told. This is the headset side of NSWP `docs/backlog/headset-clips-for-astra.md` (asked by the owner on 2026-12-15). The laptop side is the orchestrator's: a log slice beside each clip, and the hand-off to Astra.

## Sending a clip (wolvic 0054, tools/log-collector.py)

1. **Record** with the Quest's own recorder: the Meta button, then Camera, then Record video. Press again to stop. Clips land in `Oculus/VideoShots`.
2. **Send** from the drop page: **Send a clip**. BitBrowser's picker opens with only videos, newest first, each with its length and size ("1:05 · 84 MB"). Press one to send it.
3. **Watch it go.** The page shows a bar and a line like this:

   `com.oculus.vrshell-…mp4: 48%, 44 of 90 MB, 4.4 MB/s, about 10 s left`

   The page stays usable meanwhile.

**What the picker lists:**
- the media library's photos and videos;
- any file in `Oculus/Screenshots`, `Oculus/VideoShots` and the usual photo folders that the library hasn't indexed yet;
- all in one list, newest first. Until 0054, the unindexed ones came last.

The debug log says, once per change:

`picker photos allowed=…, videos N, Oculus/VideoShots readable=… (N files), newest <name> (<length>)`

**What the drop page keeps:**
- It takes up to 256 MB per file, about three minutes of recording.
- If a send breaks off (Wi-Fi drops, the page closes) or stalls for 60 s, nothing half-written stays in the inbox. The page says "not sent: … Try again", and the log says `drop: not saved: <name> stopped after N of M bytes`.

**Tested against a stand-in, not the live drop** (2026-12-15).
- **The page:** the drop page ran on a loopback port, reading uploads at 4 MB/s, a Wi-Fi-like rate. A 90 MB clip went through the page's own clip input, twice.
  - Each took 23 s and was saved whole (94,371,840 bytes).
  - Progress updated throughout.
  - The page stayed responsive: a 50 ms ping round the page's event loop came back on time 99% of the time over 454 tries, with one task of 63 ms.
- **The server:** `tests/collector/drop_clip.py` covers a whole 90 MB clip, a send cut off at 3 of 10 MB, and a send that stalls. It runs on loopback only.
- **Not yet tested:** the headset's own Wi-Fi with a real recording. That's the first check on the next build.

## The drop page follows the laptop (wolvic 0054)

A dev build keeps the drop page open beside the home page. A restored tab left at an old address of the laptop (on 2026-12-15, `192.168.68.85` while the laptop was `.82`) now moves to the laptop's current address.

A tab counts as the old drop page when it is at:
- the same scheme and port;
- another host on the visitor's own network;
- one of the drop page's own pages (`/`, `/builds`, `/perf`, `/meter`, `/apk…`).

Before 0054 a tab followed only from the address the build was made with, and today's builds have none. The log says `drop: a tab at <old> follows the laptop to <new>`. If the laptop can't be reached, the page's error shows which address was tried.

## Later, only if the Quest's recorder is too many presses away: "Keep the last 30 seconds"

This is a design only, not built. Sending a recording takes about five presses today (Meta, Camera, Record, stop, then Send a clip), and the moment has to be started *before* the fault. A replay buffer turns that into one press *after* it.

**What it would be:**
- **"Keep the last 30 seconds"**, a switch in BitBrowser's menu (Developer options, dev builds only).
  - While it's on, BitBrowser encodes its own frames into a ring buffer held in memory.
- **"Send the last 30 seconds"**, a button in the same menu and in the VR menu.
  - It writes the buffer to a file (`bitbrowser-last30-<time>.mp4`) and sends it to the drop page.
  - It reuses the drop page's file endpoint, with the same progress, and the same log line on the laptop.

**How:**
- **Picture.** BitBrowser draws every frame it shows: its windows, and a WebXR world's layers, which pass through its compositor. When the switch is on, one eye's final image is copied each frame (at most 30 a second, scaled to 1024×1024) to the input surface of a hardware H.264 encoder (MediaCodec).
  - It gets a key frame every second.
  - Encoded pieces go into a ring buffer of about 31 seconds, holding whole one-second groups.
  - At 4 Mbit/s that's about 15 MB of memory.
  - Sending writes the groups from the oldest key frame on into an MP4 (MediaMuxer). No re-encoding.
- **Sound** (a second step): Chromium's audio output, tapped before it reaches the speakers, is encoded as AAC into the same ring.
  - This needs no Android permission, because it's the browser's own sound.
  - The owner's voice would need the microphone, so it's left out unless asked for.

**Why not Android's screen recording (MediaProjection):**
- It asks the visitor each time a recording starts.
- It records the whole headset, other apps included.
- Whether the Quest allows it for a third-party app isn't known.

BitBrowser's own frames need no prompt, and show only BitBrowser.

**Costs and limits:**
- **Frames.** A copy and a hardware encode each frame. On a GPU-bound world this could cost a frame now and then, which is why it's a switch, off by default, and its cost appears in the per-world frame-rate report (`BitBrowserPerf`).
- **Not shown:** the Quest's own menus, the passthrough camera, other apps, and the second eye.
- **Memory.** Memory is fixed at about 15 MB plus the encoder's.

**Before building it:** check that the encoder runs alongside a WebXR session on the Quest 3S without dropping the world below its frame rate. That needs one spike build with a fixed test scene.

## The headset log, one file per play session (tools/log-collector.py, 2026-12-15)

`logs/headset.log` was one 231 MB file, and BitBrowser's own lines had a time but no date, so days ran together. Now:

- **One file per play session**, under `logs/sessions/`, named by when the session began (`20261215-142254.log`).
  - A session begins when BitBrowser starts (its `debuglog started` line), or after 10 minutes without a push.
  - On a restart, the lines before the start line go to the old session.
- **`logs/headset.log` is a link to the newest session**, so whatever reads it reads the session going on now.
  - A follower must follow the name (`tail -F`), not the file (`tail -f`), to cross into the next session.
- **The old single file** is kept whole the first time, as `sessions/until-<when it was last written>.log`.
- **Every line carries its date.** BitBrowser's own lines (`E 14:22:54.471 …`) become `E 12-15 14:22:54.471 …`, like the system log's lines and the drop page's notes.
  - A time more than an hour ahead of the laptop's clock was written before midnight, so it gets the day before.
  - A reader that matched `E HH:MM:SS` needs to allow the date.
- **`perf.jsonl` is unchanged**, except that each world now names its session's file (`"session": "20261215-142254.log"`).

`tests/collector/sessions.py` covers:
- keeping the old file;
- the split on a start, and on silence;
- the system log's copy of the start line, which begins nothing;
- dating across midnight;
- the session name in perf.jsonl.
