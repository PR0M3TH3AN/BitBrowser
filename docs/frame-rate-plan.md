# Frame rate on Quest 3S: the plan

December 14, 2026 · The browser's share of the CombatRig blocker

The target is 72 delivered frames a second on Quest 3S: 13.89 ms for the
whole frame. A fast page callback doesn't prove that; only frames the headset
shows do. CombatRig itself belongs to the Worlds session; this plan is the
browser's half (the APK and the engine). Measurements come from the owner's
headset. Nothing here installs on it.

## Now: four builds, one change between each

All four use the same engine base and are signed with the desktop test key.
Each installs over the last and keeps its data.

| Build | Label on the headset | What changes |
| --- | --- | --- |
| A | BitBrowser Dev | Today's door-place build. Wolvic's native code at -O0 (unoptimised), test log on. |
| C | BitBrowser Dev C-O2-nolog | A with native code at -O2 and no test log. |
| D | BitBrowser Dev D-cadence-nolog | C plus chromium 0021, 0023 and wolvic 0036 (the frame hand-off work). |
| B | BitBrowser Dev B-O2-log | C with the test log on, as every test build is from now on. |

The order on the headset is A, C, D, B:
- **A to C** is what the optimiser and the log are worth together.
- **C to D** is Codex's frame hand-off changes alone. CombatRig keeps a fixed
  0.9 scale, so this mostly measures 0021's surface trims, not 0023.
- **C to B** is the test log's own cost. If it's large, frame-rate numbers we
  report come from no-log builds.

C and D are the closest to what a visitor runs: the engine is an official
build in all four, and they carry no test log. A release APK differs only in
signing and the debug flag, and signing releases is the owner's step.

The measure is the kit's meter on the Cathedral (`?meter`, then *Send meter
report*), plus CombatRig by feel. No new builds until those reports are in.

## Next, in order, once the reports are in

Each step changes one thing, in its own build, compared with the build before.

1. **The light scene, in both browsers.** Run [gpu-check.md](gpu-check.md)'s
   light, pixel-load, draw-call and stereo-bounds trials, in BitBrowser and in
   the headset's own browser, at the same eye size and refresh rate. The check
   page is served on loopback through `adb reverse`, which is the owner's step;
   without adb it would need an https address the headset can reach.
   - If both browsers manage the light scene, the browser isn't the
     bottleneck there: the game's own costs go to Worlds.
   - If only BitBrowser struggles, go to step 2.
2. **Where the frame goes.** Trace 0021's slices (`BitBrowser.XR.QueueFenceWait`,
   `Blit`, `SurfaceSwap`, `WolvicSync`) through Wolvic's hand-off, beside the
   headset's delivered and stale frames ([xr-frame-time.md](xr-frame-time.md)).
   Only after that, try `--bitbrowser-xr-immediate-copy` in a test build. It
   gets a Settings toggle only if repeated runs show fewer missed frames
   without stale images, tearing, input lag, heat or trouble on exit,
   re-entry and doors.
3. **Eye rectangles before any automatic scale.** Confirm 0023 and wolvic
   0036 in both eyes at 100%, then 75%, then 100% again, through leaving and
   re-entering VR, and through a door. Only then consider a scale that
   changes by itself.
4. **Foveation**, verified on the device's own counters (the logs so far all
   show `Fov=0`), not by the page asking for it.

## Found in the 19i review (2026-12-16)

A read-only review of 19i found these in the code. Each needs a headset
measurement before a change, and none comes with a promised frame rate.

- **The badge measured the wrong thing, and wasn't drawn.** It counts the
  headset's frame opportunities, so it can say 72 while a world makes far
  fewer fresh frames. It sat in the door's scene, which isn't drawn while a
  world runs; wolvic 0076 draws it over the world. Next: show the world's own
  fresh frames beside the headset's rate, with dropped and stale frames, CPU
  and GPU frame time, GPU use and temperature. Most of it is already
  measured in `BitBrowserPerf` and `BrowserWorld`.
- **The GPU timer ran on every eye of every frame.** wolvic 0076 times one
  draw in eight.
- **Chromium's stereo eye rectangles are dropped.** The engine receives
  them, but Wolvic assumes two equal halves. Restore the backed-out
  rectangle fixes (step 3 above) before any automatic scale.
- **The immersive path can wait up to 250 ms for a world's frame**
  (`wvr_manager.cc`). Look at a deadline-aware hand-off, so a slow world
  can't hold up the browser's own panels.
- **Every immersive frame is copied once more** into an intermediate
  texture (`ExternalBlitter`, `ExternalVR`). Measure the copy (the blit
  timer's minute line) before trying to render straight into the OpenXR
  swapchain.
- **A shader wasn't freed on shutdown** (the blitter checked the wrong one).
  Fixed in wolvic 0076.

Order: the badge first, so the rest can be measured; then eye rectangles;
then the 250 ms wait; then the copy; then automatic scale and foveation.

## Kept as they are

- **WebGL 2 stays the baseline.** WebGPU compute working on the headset
  doesn't show immersive stereo works: that needs a real XR projection-layer
  submission and a sustained comparison before any game moves renderer.
- **The Chromium security rebase is its own work**, tracked apart from this,
  with tests for doors, permissions and the compositor.
- **Sign-in stays optional, and ordinary browsing keeps working** without the
  kit or NSWP.
