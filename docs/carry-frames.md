# The background between two immersive pages

**In the Dev builds since `2026-12-21-picker`; not yet checked on a headset.** The pair is Chromium 0038 after `240b4e93b7`
and Wolvic 0092 after `9e5bbdf`. The original patch series still starts at
`2b07fb4280` and `5e1069d`. No new browser API, permission, grant or
cross-origin data. Same-document doors remain the page's responsibility.

## From navigation to the first frame

1. A navigation that the browser already carries sets the shared
   `navigationTransitionActive` flag through `WolvicXrIntegrationClient`.
   The shell sees `ExternalVR::VRState::LinkTraversal`. A submission
   re-reads the flag inside the publication mutex. A late push cannot
   restore the value it read before waiting for that lock.
2. Wolvic samples the traversal on the render thread before and after
   waiting for the frame. During carry it can keep drawing the interstitial
   without the normal 250 ms wait for unchanged frame IDs. It picks one
   handler for both eyes. The OpenXR swapchain's existing clear becomes
   opaque navy (#050d20) beneath the browser's interstitial, panels,
   controllers and notices. The clear color resets immediately after each
   eye binds. There is no additional shader, animation, site image, copy or
   readback. The browser cannot assume the departing site's motion preference.
3. `WvrApi::StartWebXR` ends the engine transition. The shell keeps its
   cover until the receiver supplies a fresh frame. The grant, session start,
   page load and a handle by itself cannot reveal the page.
4. `WvrDevice` serializes session teardown before creating a new WVR
   thread, graphics delegate and surface. The Java object identifies the
   presentation even if its integer handle repeats. The shell checks the
   two side-by-side halves that `WvrApi::SyncState` publishes, the current
   surface object and a newer timestamp across the actual Android
   `updateTexImage`. It rechecks the live frame under the publication lock
   before installing the receiver's draw handler. A failed update, old
   texture or missing view keeps the native cover. Image color never
   determines readiness. A valid submission can be black or white.
5. Cancellation before teardown can restore the same live producer on
   its next fresh buffer. Once a session is gone the browser owns recovery.
   Existing intermediate-page, failure, permission, Menu and exit paths
   retain their timers and input routing. Normal sessions without carry
   keep the usual acquisition path. With an older engine Wolvic does not
   arm the new cover because the optional acquisition method is absent.

The render-thread counters report accepted handoffs, missing or invalid
views, failed acquisitions and elapsed time from first observed carry to
acquisition in the existing optional performance log. Those numbers cannot
prove presentation. No site names, surfaces, addresses or images are
recorded by the new code.

## Checking the candidate

After applying both patch series, with a JDK and a C++17 compiler on PATH,
run from BitBrowser with the two patched source roots.

```sh
sh tests/carry/test.sh "$WOLVIC" "$CHROMIUM_SRC"
python3 tools/openness-check.py
```

- B01 and B02 have host coverage for partial eye metadata, a reused handle,
  failed or unchanged acquisition, a newer surface during acquisition and
  a buffer after release. B04 has a check for ordinary inactive state.
  These use the production C++ header and Java class with a stand-in for
  Android buffers. They cannot establish actual fence behavior, simultaneous
  redirects across tabs, JNI binding or visible stereo continuity.
- Device work remains for V04, P03, A01–A03, B01–B04 and Q01. Check
  navigation during teardown and acquisition, same-site and cross-site
  doors, a framed door, a delayed intermediate Airlock and a never-XR page,
  a failed page, Retry, Back, trusted panels, headset removal and Menu exit.
  Include an old SDK and a plain site. Verify both eyes through a full turn.
  Confirm the target's buffer timestamps advance, including after resume.
  The new checks observe submitted metadata and cannot prove that either
  eye's pixels were painted correctly inside a site's own image.
- Compare the previous build and this static cover on Quest 3S at the same
  refresh rate, eye sizes and thermal state. Record separate page and runtime
  intervals, p95/p99, consecutive misses, first stable target, memory and
  temperature over twenty hops, both warm and cold. Do not promote a
  build with a stuck cover, stale source, hidden trusted UI, mismatched
  eyes or new misses on a stable lightweight route.

To roll back, omit 0092 and 0038 together, retaining the previous carry,
interstitial and permission paths. No saved preference or protocol needs
migration.
