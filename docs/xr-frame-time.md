# Measuring the WebXR frame path

See [the frame-rate plan](frame-rate-plan.md) for the order of work, and [GPU checks and the Quest test route](gpu-check.md) for the browser comparison, viewport patches and local counter reader.

The target for the reference headset is 72 delivered frames per second, or
13.89 ms per display interval. Check the actual refresh rate on the device.
A fast page callback does not guarantee that the compositor received a frame.

The Chromium patch for the WVR delegate applies independently of the home
page changes. Use the normal build recipe. In an Android Chromium trace with
the gpu category enabled, examine these CPU slices.

| Slice | What it measures |
| --- | --- |
| BitBrowser.XR.QueueFenceWait | Submitting a GPU dependency. GPU execution may wait later. |
| BitBrowser.XR.Blit | The intermediate texture copy, including context changes and surface swap. |
| BitBrowser.XR.SurfaceSwap | Queueing to the Android SurfaceTexture, inside Blit. |
| BitBrowser.XR.WolvicSync | The synchronous handoff to Wolvic before returning the next pose. |

Do not add nested durations. Sync includes legitimate pacing. Compare with
delivered frames, missed intervals and GPU utilization. No site or player
identifiers are included. Compare a simple XR scene, a menu, transit and the
same seated route in both browsers, with matching eye sizes and refresh rates.

The default path retains the original swap interval. For a developer build
trial only, start the Chromium process with the command-line switch
`--bitbrowser-xr-immediate-copy`. Confirm the process received the switch.
This requests interval zero on the intermediate EGL producer while that
surface is current. The display compositor, acknowledgement and GPU fences
remain in charge of presentation and buffer reuse. A driver may ignore it.
Restart without the switch for the control. Keep this off by default until
multiple runs show fewer missed frames without stale images, tearing, input
lag, overheating, or regressions on exit, re-entry, and door crossings.
Check a failed swap follows the existing dropped-frame path.

The two translation units in Chromium patch 0021 have been syntax-checked against
the Android ARM64 tree. No APK or device result is implied.
