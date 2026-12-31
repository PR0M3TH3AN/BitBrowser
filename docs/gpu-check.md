# GPU checks for Android XR

December 14, 2026 · Development branch · Headset verification pending

## Decision

Keep the existing WebGL 2 path as the comparison baseline. Plan a separate Chromium security rebase before public distribution. Stock Chromium lacks this project's Wolvic device, navigation, permission and shell integrations. The [Wolvic M150 release](https://wolvic.com/blog/chromium_release_1.4/) and the [upstream version](https://github.com/Igalia/wolvic-chromium/blob/wolvic/chrome/VERSION) checked today match the local engine at 150.0.7871.93. The [upstream comparison](https://github.com/Igalia/wolvic-chromium/compare/2b07fb42803a2a0e3d0ef9c42d149af2bf882acb...wolvic) showed one newer change, a browsing-data bridge. [Android Chrome has shipped later milestones](https://chromereleases.googleblog.com/2026/10/chrome-for-android-update.html). Check the latest supported security target again when starting a rebase.

### Source findings

* Chromium's Android GPU service enables WebGPU by default in `gpu/config/gpu_finch_features.cc`. The ARM64 build has Dawn Vulkan objects. GPU preferences, the adapter blocklist, driver, available features and secure context still govern access. [Chrome's Android WebGPU announcement](https://developer.chrome.com/blog/new-in-webgpu-121) describes Chrome. Test the actual APK. Keep driver protections in place.
* Immersive WebGPU requires a separate session feature, XR-compatible adapter and projection textures. `device/vr/public/cpp/features.cc` defaults the binding off. The Wolvic device in `wolvic/browser/vr/wvr_device.cc` omits WEBGPU. `wvr_graphics_delegate.cc` allocates GLES shared images, copies into SurfaceTexture and synchronizes with the shell. Upstream Android OpenXR has distinct shared-image usage and Y orientation for WebGPU. Blink's array swap chain also copies into side-by-side storage. A flag cannot supply these pieces.
* Fixed foveation is unconfirmed. The local WebGL base layer lacks a fixedFoveation property. Blink's projection layer stores a float. The inspected Wolvic OpenXR path does not set an XR_FB_foveation profile. Three's getFoveation returns a stored request. Even a [layer value](https://developer.mozilla.org/en-US/docs/Web/API/XRWebGLLayer/fixedFoveation) needs confirmation in device counters. Applying foveation to the shell's final texture draw alone could leave the expensive page shaders running at full resolution.
* The shell requests 72 Hz for the Quest 3 device family. Check the device's actual rate. Chromium can report a null session rate. Never infer misses at an assumed rate. The local COMBATRIG branch already recognizes Android BitBrowser in its balanced profile. Verify actual eye dimensions on both direct and portal arrival.

### Dynamic viewport experiment (reverted)

Chromium 0024 reverted 0023 and Wolvic 0043 reverted 0036. The current series does not carry the dynamic crop through to the headset. Use a fixed framebuffer scale before session entry. A browser exposing requestViewportScale alone cannot establish that the right eye will be aligned. The following describes the original experiment.

1. When two immersive views use [dynamic viewport scaling](https://developer.mozilla.org/en-US/docs/Web/API/XRView/requestViewportScale), Blink must return the same right-eye origin that it forwards to the compositor. Shrink the width inside the right half. Keep its origin at the seam.
2. The Chromium Wolvic manager used only the allocation size. Carry normalized crops on each frame through the existing WebXR frame lifecycle. At the next pose request, send the previously rendered frame's crops through the existing shared state. Keep the texture allocation and GPU fences intact.
3. The shell's ExternalBlitter accepted the crops but always sampled two fixed halves. Use the incoming top-left texture coordinates in Chromium builds and fall back to the original halves for invalid data. The other backend keeps its prior behavior.

A fixed framebufferScaleFactor set before entry changes the overall allocation. The viewport fix is relevant to pages changing the rendered subrectangle during a session. It does not by itself speed up a game using only fixed scale. Make no automatic scale changes until the crop trial passes in both eyes.

## Reproduction

Run from the BitBrowser repository. Use a developer headset already connected and authorized for ADB. The server binds to loopback and serves only the four page files. In one terminal run the server and in another set up forwarding.

```sh
python3 tools/serve-gpu-check.py
adb reverse tcp:8946 tcp:8946
```

Open [the local check](http://127.0.0.1:8946/) in each browser. Use the same device, OS, room temperature, refresh rate and measured buffer dimensions. Use a release-like APK with debug forwarding off for measurements. The page stores results in memory until reload and sends no reports. Review adapter details before sharing. Remove the forwarding rule with `adb reverse --remove tcp:8946` and stop the server after testing.

1. Run **Check graphics**. Compare the WebGL renderer before and after entering XR. Renderer strings may be masked. Compare the WebGPU compute readback and fallback status separately. A successful calculation establishes ordinary WebGPU execution. If available, the separate WebGPU VR button requests the webgpu feature, creates a projection layer and submits 60 stereo clears. Verify a dark blue field in both eyes. Rejection is a valid result to record.
2. Run the light scene at 100% three times. Repeat the same route at 75%. Change one variable at a time. Actual eye dimensions matter more than the requested percentage. The 12-second tests omit approximately two seconds of startup. Callback intervals include application scheduling. CPU submission time includes driver waits. Optional asynchronous GPU timer samples cover GL drawing only. Missing numbers mean no valid observation. Check hardware presentation separately.
3. Compare Pixel load with Draw calls. The former adds fragment math. The latter divides the same viewport into 256 scissored submissions per eye. A large pixel-scale response points toward pixel cost. A draw-call penalty with little scale response suggests CPU or driver overhead. Slow light scenes confined to one browser warrant [frame handoff tracing](xr-frame-time.md).
4. Run Viewport check separately. It requests 100%, 75%, then 100% within one allocation. Inspect the recorded eye rectangles. An unchanged size means the trial did not establish dynamic scaling. Inspect both eyes for margins, drift, inverted edges and seam overlap during transitions. Test interruption, resumption, a fresh session and a door crossing. Stop if there is discomfort.
5. Repeat a deterministic COMBATRIG hangar, loading, Water Plant cockpit and return route, including ten minutes of sustained play. Pair page timings with device delivered frames, stale frames, tracking, clarity and thermals. At 72 Hz the whole frame has 13.89 ms. Check both browsers independently and compare the current APK with a patched build. Do not change simulation tick rates to improve the rendering counters.

For a bounded recording with Android debugging available, collect only counters. Save each test separately. Remove unrelated processes using the numeric PID option if necessary.

```sh
adb logcat -v threadtime -T 1 -s VrApi:I > trial.log
# Stop logcat after the trial, then summarize the file.
python3 tools/xr-stats.py trial.log
```

For a completed file, use `python3 tools/xr-stats.py --pid 1234 trial.log` with the relevant process ID. The script accepts standard threadtime lines and the local collector's L prefix. It deduplicates timestamp and process, groups by target rate and retains only numeric counters. The sample count describes reports, not individual frames. Raw App values can be implausible at startup. Keep separate recordings for warm measurements. If the headset omits VrApi output, use its performance tools instead.

## Further work

First measure time spent between page submission, the intermediate copy, Wolvic's wait and the OpenXR compositor. Test multiview only when the context exposes it and verify shader compatibility. A separate WebGPU prototype must validate adapter selection, texture sharing, array layout, color and orientation, fences, cancellation, device loss and crossings. Compare against WebGL using matched scenes and resolution. Keep session consent and the Airlock unchanged.

### Local checks

```sh
python3 tests/gpu/check_stats.py
python3 tests/gpu/check_server.py
python3 tests/gpu/viewport.py
node tests/gpu/feature-check.mjs
python3 tools/openness-check.py
# Use the shared heavy-run lock, with Playwright on NODE_PATH and IWER_JS pointing to iwer.min.js.
~/bitbrowser-build/heavy-build.sh node tests/gpu/smoke.mjs
```

The coordinate test compiles the crop math from the actual patches. The browser check uses synthetic IWER timing. Neither establishes headset performance.

## Two-layer multiview trial

Choose **Two-layer multiview** with the same eye size in each browser. The check requires WebGL 2 with OVR_multiview2, two equal full side-by-side eye rectangles and no MSAA. Reject a changed viewport, tracking loss, interruption, or missing round. Inspect both views for swaps, gaps, depth, shimmer, and tracking while turning. Stop on discomfort.

Each of four rounds lasts four seconds. Ignore the first second of each. Compare separate eyes, layered, layered, then separate. Both routes draw the same 128 strips per eye with live view and projection matrices. Separate uses 256 submissions. Layered uses 128 submissions into a two-layer color and depth target and one more to copy both colors to the XR base layer. This tests real multiview through WebGL. It does not implement a layered compositor or preserve hardware foveation on the intermediate target. Keep the ordinary renderer for worlds.

The report includes CPU submission and callback cadence for each round. ANGLE rejects elapsed-time queries around multiview draws, so neither route takes them. Inspect delivered frames separately. Neither CPU submission nor emulator cadence establishes headset FPS. No result from this scene establishes compatibility with a world's materials or effects.

### Laptop checks

Run the offline render test with playwright-core on the Node module path and CHROME set to a local executable. SHOTS selects an optional private output directory. ANGLE selects gl or vulkan. TIMED=1 uses 1260 × 1320 per eye and an extra control that stops at the layered target. This control never presents. Each wall-time sample includes eight submissions with flushes, drained by one pixel read and divided by eight. It includes driver work and synchronization. Never do this read during the VR trial.

```sh
node tests/gpu/multiview-test.mjs
TIMED=1 ANGLE=gl node tests/gpu/multiview-render.mjs
TIMED=1 ANGLE=vulkan node tests/gpu/multiview-render.mjs
```
