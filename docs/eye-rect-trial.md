# Private Quest eye copy trial (Wolvic 0290)

A smaller WebXR source can still leave the shell shading the entire OpenXR
eye twice per frame. Try the original UV halves in smaller centred viewports
and submit those same rectangles at the original pose and field of view.
No swapchain resize, change to page resolution, crop, new API or setting.
The full clear, source sampling, fences and swap order stay as before.
A held image retains the last successfully released rectangle per eye.
A newly drawn panel or loading screen uses the full eye.

**Off by default.** Requires a separate private non-store Oculus OpenXR
binary with `-DBITBROWSER_PRIVATE_EYE_RECT=1` on every native translation
unit, plus the existing timed private `nswp.gpuTime(20, true)` call.
Use Chromium 0068 and Wolvic 0288 together as in [GPU time](gpu-time.md).
Keep Overlap off and hide notices and the badge. Only focused opaque VR
with a current, acquired, ordinary page image and no panel, crossing or
passthrough is eligible. Require two identical eyes, complete stereo halves,
exact source aspect ratio, integer centred margins and at least half size.
Otherwise draw the full eye. Cancellation or expiry restores full size on
the next new picture.

For 1680 × 1760 eyes, a 1008 × 1056 source per eye gives (336,352) and
64% fewer destination pixels for the final quad. At 840 × 880 the offset
is (420,440) and that reduction is 75%. Neither figure predicts GPU time.
Look for two “BitBrowser private eye … submitted” lines on changes after
successful xrEndFrame. These establish accepted rectangles only. Validate
edge sampling, text, stereo alignment and sharpness on the headset.

Compare two otherwise identical binaries A (default) and B (defined),
both with copyTrial true, in warmed A/B/B/A windows with the same pose,
scale, samples, foveation and clocks. The original clear and timer changes
are common to both. copyTrial alone says nothing about the rectangle.
Check a stereo grid, head turns, recenter, badge, menus, missed frames,
crossings and VR exit. Reject seams, stale edges, clipping, blur, pose
changes or any failure to return to full size.

Run `sh tests/eye-rect/test.sh /path/to/patched/wolvic` for compile-only
helper checks and source integration assertions. Native compilation,
runtime behavior, picture quality and frame gains require separate trials.
