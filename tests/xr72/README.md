# XR frame timing trials

For the private Chromium 159 integration see [the port instructions](m159/README.md).

These are separate experiments outside the release patch series. Start from
the Chromium and Wolvic sources with the normal patches on this branch.
Check one variable at a time. For host checks, set either or both paths.
The script copies touched files into a temporary folder.

```sh
WVRROOT=/path/to/chromium/src SHELLROOT=/path/to/wolvic sh tests/xr72/check.sh
```

Use Python 3, Git and a C++20 compiler. The eye test uses surfaceless Mesa
with EGL and GLES development headers. The shell checks exercise Java wiring,
a fake refresh API and a small GLES pixel comparison. They do not emulate the
headset compositor. The Chromium check compiles the actual blit, fence and
submission methods against a fake queue and verifies ordering in Blink.

## Compare on a private build

Apply each desired patch with `git apply` from its target source root.
For a valid comparison use the same scene, poses, browser build settings,
eye size, antialiasing, requested refresh and headset thermal state. Repeat
in reverse order. Record actual refresh, frame intervals, dropped frames,
GPU time and pose age. A higher panel refresh alone does not count as a gain.

* **early-fence.patch** targets Chromium. With overlap active, compare the
  default with `--enable-features=BitBrowserOverlapEarlyFence`. The browser
  can send Blink its buffer reuse fence after the last source read, before
  Android swap. Blink must still wait on that fence. The shell still receives
  the image after swap. In a GPU trace compare WvrManager::EarlyBlitFence,
  WaitForGpuFenceReceived and WvrManager::OverlapSubmit waited_us. If the
  swap does not hold up submission, expect little benefit. The host model
  inserts an 8 ms swap stall to test message ordering only.
* **eye-triangle.patch** targets Wolvic. Build with the C++ definition
  `BITBROWSER_PRIVATE_EYE_TRIANGLE=1` for the non-store OpenXR Oculus path.
  Compare each eye with the original quad at full size and reduced source
  sizes. Check the seam, orientation and edges. The host test permits one
  byte value of interpolation error per channel.
* **world-refresh.patch** targets Wolvic. The developer switch starts off.
  Use a separate run to request 90 Hz in immersive VR when the normal target
  is 72 Hz and both are offered. Verify fallback on rejection, then confirm
  ordinary refresh after leaving VR. Keep this off for the 72 FPS comparison.

## Hardware foveation

Start with the [matching framebuffer check](foveation-followup.md) on the
normal series. If the driver accepts setup but a matching attachment fails,
compare [plain QCOM enablement](plain-foveation.md) in a separate ANGLE
build. Keep the two eyes, density, dimensions and smoothing fixed.

None of these trials establishes a speed improvement until tested on device.
