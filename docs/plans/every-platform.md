# One release for every platform

**Asked:** 2026-12-23, by the owner: Linux and Windows builds for PC headsets such as the Index, and then "make that our
target so we can build each release on each platform. Build releases on our desktop and push them to GitHub. Don't build
on GitHub each time."

**When:** the owner, the same day: "after the speed tests, lets get quest right first". This page is the plan. No porting
starts before the Quest speed tests are done.

**What this rests on:** code read and merges tried on paper. Nothing here has been compiled, and nothing has run on a PC
headset.

## 1. Move the engine to a newer Chromium

Today's engine is 150.0.7871.93. Chromium can use a headset on Linux from 157 on, behind `--enable-features=OpenXR`;
NVIDIA's own driver needs 161 and Wayland, and a SteamVR fix is in 162
([the author's list](https://github.com/utzcoz/chromium-webxr-linux)).

**Target: 162.** It branches on 11 January 2027 and is due as stable on 2 February. One move serves the Quest and Linux.
Work can start on the branch, before it is stable. If 162 slips, 161 does for everything but the SteamVR fix.

**The size,** tried by merging each changed file onto 159.0.8154.112, the newest stable one:

| Part | How much | Conflicts at 159 |
|---|---|---|
| BitBrowser's changes to shared Chromium files | 32 files, 1,434 added lines | 3 places in 2 files (`vr_service_impl.cc` and `.h`) |
| Wolvic's changes outside its own folder | 164 commits, 40 files | 14 places in 9 files, 8 of them Android only |
| The `wolvic/` folder, ours and theirs | 140 files, about 18,000 lines | None by merge; it must be made to compile |

- **A clean merge isn't a working build.** Of 367 headers that `wolvic/` includes, one is gone in 159.
  Changed functions behind headers that remain only show when it compiles.
- **The real risk is the Quest's picture path.** Chromium changed how a page hands over a finished frame
  (`SubmitFrameDrawnIntoTexture` and its neighbours in `vr_service.mojom`). `wolvic/browser/vr/` answers those calls, and
  that is where our black frames came from before.
- **Wolvic's engine branch is still on 150,** so the move is ours to do. Its runbook and scripts (`wolvic/REBASE.md`,
  `wolvic/tools/rebase/`) are for this job. If Wolvic moves first, we take theirs.
- **Worth doing for the Quest alone:** a browser has to keep up with Chromium's security fixes before other people use it.

**The Quest must not get slower.** The new engine goes out alone, with a way back built beforehand, and stays only if a
same-day comparison on the headset is no worse than 150.

## 2. Which of our patches go where

| Part of patches/chromium | Changed lines | Desktop |
|---|---|---|
| `wolvic/bitbrowser` and its page side: `window.nswp`, doors, what a visitor carries | 2,360 | Moves to a folder both browsers use. No Android code in the files themselves |
| Shared Chromium code: carrying VR, `sessiongranted`, `offerSession`, timing | 1,507 | Mostly as it is |
| `wolvic/browser/vr`: the Quest's picture path | 1,963 | Not used. PC headsets go through Chromium's own OpenXR code |
| The rest of `wolvic/`, and its Java | 1,934 | Not used. Desktop needs its own version of what still matters |

The Quest keeps its present path; nothing found speaks for changing it.

**Desktop starts from Chromium's own browser, not from Wolvic's app.** Tabs, settings, downloads, passwords and profiles
are there already, and so are the small panels it draws inside a headset (`chrome/browser/vr`; Windows today, Linux still
in review). Our part is the name and look, the Airlock, the door questions, and the bridge. Building our own shell would
mean writing all of the rest again.

## 3. The order

1. **No build needed:** open our worlds in Chrome on Windows with a PC headset, and see what the controllers and hands do.
2. **Engine 162 on the Quest:** merge, compile, compare, way back.
3. **Shared folder** for `window.nswp` and the doors, with the Quest build unchanged by it.
4. **Linux,** then **Windows.** Linux first, because the build machine runs it.
5. **Controllers:** the kit draws hands on Quest controllers only. Index controllers need their own model, finger poses and
   place for the wrist menu, set with the owner's pose tools. That is kit and art work, the same for every browser.
6. **Later:** carrying VR between worlds without the headset's waiting room, and our own VR menus on desktop.

The Steam Frame gets a trial of the Android build when somebody has one. Phone, TV and macOS stay as in
[platforms.md](../platforms.md).

## 4. What each first release can do

| | Quest | Linux | Windows |
|---|---|---|---|
| Flat pages, tabs, settings | Yes, in VR | Yes, a desktop window | Yes, a desktop window |
| Worlds in a headset | Yes | Yes, with SteamVR, Monado or WiVRn; NVIDIA on Wayland only | Yes, with the headset's OpenXR program |
| Index and Vive controllers | No | Chromium knows them; our hands come later | The same |
| Doors between worlds, Airlock | Yes | Yes, Airlock in the desktop window | The same |
| VR kept through a door | Yes | Not promised: the headset may show its waiting room | The same |
| Room layout, Agents panel, VR keyboard | Yes | No | No |
| Updates | Installs from inside | Says there is a new one, with a link | The same |

## 5. Building and publishing

- **One commit, every platform, on the build machine.** `tools/check-build-inputs.sh` runs first and grows a part for each
  platform. GitHub keeps building nothing; `openness.yml` only checks rules.
- **One GitHub release for each version,** one file a platform, each with its SHA-256. A platform that fails is left out and
  named. It never holds the Quest back.
- **Each platform needs its own output folder,** perhaps the size of today's 46 GB each (a guess, not measured).
- **The first full engine build is a night run, and it is measured.** The build machine has only ever rebuilt an engine
  from kept objects (2 to 10 minutes). The move to 162 starts from nothing: run it alone overnight, and write down the time,
  the most memory used and the folder's size. The Linux and Windows builds are planned from those figures.
- **Dev builds are built, signed and uploaded on the build machine,** each at a commit named beforehand, then downloaded
  again and checked against the SHA-256 before the feed names them.
- **The update feed:** `updates/dev.json` stays the Quest's alone, unchanged, because builds already installed read it and
  accept only an `.apk` there. Linux and Windows get files of their own beside it, so neither can be offered an APK.
- **Signing:** test builds use the test key already on the build machine. The owner's release keys stay with the owner; no
  key is copied anywhere. A build signed with the test key can't be updated to one signed with the release key, so builds
  for other people wait for the release key.
- **Windows from Linux** works for Chromium, but needs a package of Microsoft's build tools made on a Windows computer, and
  such builds can't report their own crashes (`docs/win_cross.md` in Chromium).

## 6. What only the owner can do

| When | What |
|---|---|
| Before Linux | Room on the build machine: say yes to the clean-up below, and choose a drive with about 150 GB free (a guess until the night run) |
| Before Linux | Where to try it in a headset. My pick: a computer with AMD graphics and Steam, which needs no change of driver or desktop session. The build machine has NVIDIA graphics on X11 and no SteamVR, so it can build Linux but not try it as it stands |
| Before Linux | Say which headset to test on: an Index, or the Quest through WiVRn |
| Before Windows | Microsoft's build tools: a Windows computer to make the package on, and their licence |
| Before Windows | A Windows computer with a headset to try it on |
| Before others get Windows builds | A code-signing certificate, or accept Windows' warning at first start |
| Before others get any build | Builds signed with the release key; and whether to ship the H.264 and AAC video parts, which have patent licences |
| With the controllers | Pose the hands on an Index controller |

### What may go from the build machine

Nothing is deleted before the owner has seen the list with names and sizes.

| What | Size | May it go? |
|---|---|---|
| APKs that are also on GitHub (39 releases on 2026-12-23) | About 7 GB | Yes, once each file's SHA-256 matches GitHub's |
| APKs never published | The rest of 20 GB | Yes, except the ways back that are ready, the newest build and any build a fault is still being looked for in. They can be built again from their commit, but not to the same bytes |
| 18 kept engines | 1.7 GB | Leave them. They take little room, and after the move an old one costs a full build |
| Unstripped libraries of published builds | Small | No. A crash report can't be read without them |
| The Android build folder | 46 GB | Not before 162 has proved itself on the Quest: the way back is built from it |

**Clearing isn't enough.** All the APKs together free 20 GB at most, on a drive with 74 GB free. Linux and Windows need
another drive.
