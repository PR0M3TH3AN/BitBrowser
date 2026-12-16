# A window to the room while pairing (19j)

The owner, 2026-12-16: "why does it not show like a floating window to the
outside? For either entering a code into the phone or scanning from the
phone's QR. This should be a floating panel fixed to the user's face that
can cut through all the BitBrowser screens and hands and controllers to see
the phone in my hand."

## What it is

While BitLogin's pairing page is up, in either direction (the phone types
the headset's code, or the headset scans the phone's QR), a small window of
live passthrough floats in front of the visitor:

- **Head-locked**, 28° wide by 21° tall (4:3), centred 15° below the eye
  line, where a hand holds a phone, about 0.45 m away.
- **Above everything**: every BitBrowser panel, the pointer, the hands and
  the controller models.
- **Opens** when BitLogin's /headset/ or /connect/ page is the focused tab,
  and when a scan starts.
- **Closes** when the page is left, when BitLogin's pages say someone is
  signed in (chromium 0034's `signedIn` hint), when the scan ends, or when
  the visitor closes it (Back; the ✕ on a bar is a later option).
- **Moves** (as built, wolvic 0082): hold grip and point; it follows the ray
  within ±30° sideways and −40° to +10° up and down. Letting go keeps the place
  in a pref. The first two times it opens, a notice says "Hold grip and point
  to move this window". The drawn bar below was the first design; the BitPortal
  Orchestrator chose grip to move for the owner on 2026-12-16, and the bar is a
  later option in TODO.md. Originally: the bar under it can be dragged. The offset is kept in a pref,
  so next time it opens where the visitor left it.
- The scan's "Hold your phone's code in front of you" notice no longer turns
  on full passthrough; the window replaces that.

## How: the options on Wolvic and the Quest

| Option | Above every panel and hand? | Smooth at 72 Hz? | Cost | Permission |
|---|---|---|---|---|
| **A. XR_FB_passthrough, a projected layer on a mesh** | Yes: one more composition layer, submitted last | Yes: the system compositor draws it at display rate, stereo, with the same latency as full passthrough | No app GPU work for its pixels. Needs `XR_FB_triangle_mesh` | None |
| B. A hole punched in the layers over full passthrough | Only if every quad layer and the projection layer are punched at the same place | Yes | Every panel's shader and the controller pass change; panel edges show seams | None |
| C. The Camera2 feed (what the scan already opens) drawn into a panel | Only if its quad is submitted last | No: one camera, mono, about 30 fps and 50–80 ms late, so the picture swims against head movement | A texture upload every frame, plus a GPU copy | `android.permission.CAMERA` and `horizonos.permission.HEADSET_CAMERA` |

**A is the cheapest and smoothest, and needs no permission.** Wolvic already
creates an `XrPassthroughFB` and a full-view reconstruction layer
(`OpenXRLayerPassthrough`, submitted first, under everything). A second
layer:

1. Enable `XR_FB_triangle_mesh` next to `XR_FB_passthrough` when the runtime
   lists it (OpenXRExtensions, DeviceDelegateOpenXR's extension list).
2. `xrCreatePassthroughLayerFB` with
   `XR_PASSTHROUGH_LAYER_PURPOSE_PROJECTED_FB`.
3. A rectangle mesh (4 vertices, 2 triangles) through
   `xrCreateTriangleMeshFB`, sized for 28° × 21° at 0.45 m.
4. `xrCreateGeometryInstanceFB` in the **view** space (Wolvic already makes
   one), so it follows the head with no per-frame work.
   `xrGeometryInstanceSetTransformFB` when the visitor moves it.
5. In `EndFrame`, push the layer **after** the projection layer and every
   quad layer, so it draws over all of them. Then push only the window's bar
   (a small Wolvic widget placed under the window, not overlapping it).
6. `xrPassthroughLayerResumeFB` / `PauseFB` to show and hide it, as the
   existing toggle does.

If the runtime lacks `XR_FB_triangle_mesh`, fall back to today's full
passthrough while scanning.

**Shape and look:** a 2 cm frame and the bar are drawn by an ordinary
widget so the window reads as a window. `XrPassthroughStyleFB` at opacity 1,
with no edge colour.

**Depth:** a projected layer is correct at the mesh's depth. 0.45 m is
where a phone in the hand sits. Nearer or farther, the picture is slightly
off between the eyes, but that's fine for reading a code.

## Java side

- `BitBrowserRoomWindow`: the rules, unit tested. `shouldShow(url, scanning,
  signedIn)` uses `BitBrowserQrScan.isScanPage`. It also keeps the offset
  pref and clamps it to ±30° yaw and −40°…+10° pitch.
- `WidgetManagerDelegate.setRoomWindow(boolean, yaw, pitch)` →
  `VRBrowserActivity` → a native call into DeviceDelegateOpenXR.
- Session URL changes, focus changes, the scan's start and finish, and the
  `signedIn` hint call `BitBrowserRoomWindow.update()`.
- The bar widget holds "Your room", a drag handle and ✕.

## Tests

- **Unit:** shouldShow for each page and state, offset clamping, and the
  scan no longer asking for full passthrough when the window is available.
- **On the runner:** the native code builds, and the existing tests pass.
- **On the headset (the owner):** the window shows over a panel and a
  controller, follows the head, closes on Back, and reopens where it was
  dragged.

## Not in it

- No recording, no frames reaching the page or the app; the compositor draws
  it.
- Nothing in WebXR worlds. Only BitLogin's pairing pages and the scan open
  it.
