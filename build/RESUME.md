# Resuming the BitBrowser baseline build

Paused 2026-11-21 for a shutdown, at the owner's word. The Chromium compile was
stopped cleanly with SIGINT; it is incremental and picks up where it left off
(about 18 GB of output in `chromium/src/out/Default` at the pause).

## Resume the compile

Low priority and five jobs, so the other sessions' checks still get the CPU:

```bash
cd ~/bitbrowser-build/chromium/src
export PATH="$HOME/bitbrowser-build/depot_tools:$PATH"
sh ~/bitbrowser-build/heavy-build.sh autoninja -j 5 -C out/Default content_shell_resources_grit content_aar ui_aar
```

Every build goes through `heavy-build.sh`: it takes the machine's one heavy-run
lock (`~/.cache/bitblocks-heavy.lock`, NSWP fleet rule 14), waits its turn, and
runs at nice 19 with idle I/O. Gradle builds too.

## Build arguments Wolvic needs (found 2026-11-23)

Wolvic's `CHROMIUM.md` omits three arguments its own `wolvic/REBASE-AGENTS.md`
says every release build since M128 needs. They are now in
`out/Default/args.gn` (the earlier version is `~/bitbrowser-build/args.gn.before`):

```gn
enable_jni_multiplexing = false
use_v8_context_snapshot = false
include_both_v8_snapshots = false
```

Without the first, `libcontent_native.so` fails to link with
`undefined symbol: kJniZeroHashWhole`. Without the other two the browser shows
blank pages. After adding them, `gn gen` and an incremental build of 142 steps.

## Then

1. `./fix_aar.sh out/Default/Content.aar && ./fix_aar.sh out/Default/ChromiumUi.aar`
   (the fixed files land in `chromium/src`, not `out/Default`).
2. Copy `Content.aar` and `ChromiumUi.aar` to a folder, and set `chromium_aar=` to
   it in `wolvic/local.properties`.
3. Copy into `wolvic/app/src/chromium/assets/`: `out/Default/snapshot_blob.bin`
   (as `snapshot_blob_64.bin`), `icudtl.dat`, `wolvic.pak`.
4. Build the Quest APK with JDK 17:
   `JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64 ./gradlew assembleOculusvrArm64ChromiumGenericDebug`
   (confirmed task name; debug is signed with the debug key, which is enough
   to sideload). `wolvic/local.properties` already points `sdk.dir` at
   `~/bitbrowser-build/android-sdk` and `chromium_aar` at `~/bitbrowser-build/aar`.

## State

- Chromium: Wolvic's branch, 150.0.7871.93, dependencies synced, hooks run.
- Wolvic: 5e1069d, submodules checked out (`KTX-Software` without its LFS files).
- Meta Platform SDK 207.0 in `wolvic/third_party/OVRPlatformSDK`, checked.
- Android SDK in `~/bitbrowser-build/android-sdk` (platform 36, build-tools
  35.0.0, NDK 27.0.12077973, CMake 3.22.1); licence accepted by the owner,
  2026-11-22.
- `adb` installed (`/usr/bin/adb`); no headset attached yet.
- `chromium/_bad_scm/` holds a broken partial checkout set aside during sync;
  safe to delete.

## Pausing the compile for another session

Freeze the build's own process group with `kill -STOP -<pgid of autoninja>` and
resume with `kill -CONT`. If a retry loop wraps the build, freeze the loop's
shell too, or stop the loop first: a non-interactive bash counts a stopped
child as a failed one and starts another copy (this happened on 2026-11-22;
the copy sat idle on `.siso_lock` and was stopped).

## Where things stood, 2026-11-22 evening

- Compile running unattended at nice 19, five jobs, about 40% through the
  remaining steps; a watcher (scratchpad `watch-build.sh`) resumes it if it
  fails. Look for `BUILD OK` at the end of `~/bitbrowser-build/build.log`.
- Wolvic's native code already builds for arm64; the Kotlin step waits only on
  the Chromium libraries.
- Next: steps 1 to 4 under "Then", then the headset (developer mode and USB).

## Baseline APK built, 2026-11-23

Unmodified Wolvic Chromium (Wolvic 5e1069d, Chromium 150.0.7871.93), debug
build signed with the Android debug key:

`~/bitbrowser-build/wolvic/app/build/outputs/apk/oculusvrArm64ChromiumGeneric/debug/Wolvic-oculusvr-arm64-chromium-generic-debug.apk`

177 MB, package `com.igalia.wolvic` 1.5, arm64 only, targetSdk 32. Contains
`libcontent_native.so`, the Meta Platform loader, the OpenXR loader and the
three assets. Not yet run on any device.

To install once the headset is connected and has allowed USB debugging:
`adb install -r <apk>`. Its package name is Wolvic's own, so if Wolvic from a
store is already on the headset the install fails on the signature; uninstall
that one first (it removes that copy's data).

## BitBrowser patch build, 2026-11-24

The crossing and the features-on patch are on local `bitbrowser` branches in
`chromium/src` and `wolvic` (see BitBrowser `docs/crossing.md`). Adding the
`sessiongranted` event name regenerates a header most of Blink includes, so the
first build after it is about 6,400 steps. Building at nice 19, five jobs,
inside a retry loop of three: to pause it for another session, freeze the
loop's shell as well as the build's group, or stop the loop first.

Two one-off compiler crashes so far (a segfault on 11-22, a bus error on
11-24), each in a different file that then built alone. No kernel errors, normal
temperatures. A third would be a reason to test this machine's memory.

## APKs ready, 2026-11-24 evening

In `~/bitbrowser-build/apks/`:
- `wolvic-baseline-2026-11-23.apk`: unmodified Wolvic, our Chromium.
- `bitbrowser-crossing-v1-2026-11-24.apk`: with the crossing and WebXR
  incubations (engine `247f47828e`, Wolvic `eecfd5c`).

Both are package `com.igalia.wolvic`, so installing one replaces the other.
Try the baseline first, then the crossing build.

A third one-off compiler crash happened during the patch build (a segfault in
`color_chooser_popup_ui_controller.cc`, 2026-11-24 ~17:00), in a file unrelated
to the patch; the retry finished the build. Three in about 7,700 steps, each in
a different file: test this machine's memory before relying on its builds.

## Trusted panel, milestone 1, 2026-11-25

Wolvic commit `f622a10` on `bitbrowser`: a page-opened window shown as a
panel over a running VR session (BitBrowser `docs/trusted-panel.md`). APK:
`apks/bitbrowser-panel-m1-2026-11-25.apk`, which also has the crossing.
Wolvic-only change, so a Gradle build of about a minute once the lock is free.
