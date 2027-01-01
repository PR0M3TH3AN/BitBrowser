# Private Android stereo buffer trial

Chromium already draws the WebXR pair into an RGBA8 Android hardware
buffer. This trial lets the shell sample that buffer in both OpenXR eye
draws. It skips Chromium's intermediate full-frame draw, Android window
swap and SurfaceTexture acquisition. The two final eye draws stay in place.
At 3360 × 1760, one full read and write represent 47,308,800 bytes of
logical traffic per frame. Caches, tiling and compression affect actual
bandwidth. Importing the image and waiting longer for the release fence
may offset the savings.

## Private builds only

Start with disposable Android ARM64 source trees for the [integrated
M159 XR candidate](../m159/README.md) and normal Wolvic through 0290.
Use absolute paths. Run from BitBrowser. Do not combine the alternative
eye triangle or eye rectangle with this trial. No upstream checkout, APK,
or release changes happen when running the checks.

```sh
D="$PWD/tests/xr72/direct"
ANDROID_CXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang++" \
  sh "$D/check.sh" "$SRC159" "$WOLVIC"
```

The checks replay both patches in scratch space, evaluate C++ protocol
assertions, and check the producer and consumer wiring. With ANDROID_CXX
they also check the ABI offsets on both sides, parse the Android EGL
importer, and verify incompatible configurations stay disabled. They do
not link Chromium or run the GPU or headset.

Apply the following to the two disposable trees only after the checks pass.

```sh
git -C "$SRC159" apply "$D/engine.patch"
cp "$D/DirectPair.h" "$SRC159/wolvic/browser/vr/"
git -C "$WOLVIC" apply "$D/shell.patch"
cp "$D/DirectPair.h" "$D/DirectEyes.h" "$WOLVIC/app/src/main/cpp/"
```

Build the private non-store OpenXR Chromium shell with C++ definition
`BITBROWSER_PRIVATE_DIRECT=1` for both A and B. The engine feature is off by
default. For B only, apply `git -C "$WOLVIC" apply "$D/enable-private.patch"`
before packaging to add BitBrowserDirectPair alongside WebXRIncubations in
the shell's own startup flags. Both builds need **Overlap frames in VR
worlds** enabled before entering. Leave the early-fence and copy experiments
off. Users and web content cannot enable the import via a page setting.

## Ownership and fallback

* The two trusted native components share the existing in-process
  VRExternalShmem. The private suffix is checked by size and version. No
  buffer handle or file descriptor goes through a page or the renderer.
* Only overlapped opaque VR pairs with a valid producer fence are eligible.
  The engine keeps the processing frame locked. Under the publication lock
  the shell checks the frame number and display generation, duplicates the
  write fence and acquires the AHB. EGL waits in the sampling context.
* The ordinary shell draw and overlay order remain intact. A direct frame
  cannot be applied without both eye draws. Finish exports a native fence
  after the reads and before acknowledging the numbered pair. Only a
  matching acknowledgement can release the frame for reuse. A cancelled
  offer closes any unclaimed read fence. An already imported buffer keeps
  its own reference through the last draw.
* A failed import or intervening panel discards that frame and reverts to
  the conventional copy for subsequent frames in that manager. A failed
  release export drains once with glFinish and reverts. Loss of the GL
  context or an invalid release ends presentation instead of pretending
  the image is safe. The Airlock, permissions and navigation rules stay
  with their existing owners.

## Required headset checks

1. Check asymmetric left and right labels, top and bottom markers, an
   sRGB ramp, seams and full-screen edges. The direct route reverses the
   shell's usual window Y mapping. Confirm it on hardware before measuring.
   Compare fixed poses and the trusted overlays against A.
2. Test rapid turns, partial frames, panel open and close, doors, suspend,
   exit and re-entry. Reject stale images, a wrong pose, flicker, loss of
   a trusted overlay, stuck submission or sustained descriptor growth.
3. Confirm matched DirectOffered and DirectRetired trace events with no
   fallback warning. For direct frames the copied mark denotes the end of
   producer preparation and the taken mark follows the final eye commands.
   Compare delivered and stale frames, pose age, GPU time and frame
   intervals in A/B/B/A order at identical 72 Hz, eye dimensions, 4× MSAA
   and requested foveation. Include both a light scene and the full tour.
   Keep the gate off unless the hardware results justify it.
