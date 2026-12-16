# Phone sign-in by QR: the headset reads the phone's code

Design note, 2026-12-11. The owner's direction (via the Orchestrator): the phone shows a QR code
and the headset reads it with its cameras. BitLogin writes the spec for what the code carries. This
note covers BitBrowser's side only. Step 2 is built (chromium 0029-0031, wolvic 0057-0061,
2026-12-15), with ZXing as the decoder: see "Order of work".

## Can BitBrowser use the headset's cameras?

Yes, without Meta's SDK. Meta's Passthrough Camera API is plain Android Camera2:

- **Permission:** `horizonos.permission.HEADSET_CAMERA` (or `android.permission.CAMERA` on older
  documentation). It's a runtime permission, so the headset asks the visitor once.
- **Manifest:** `<uses-permission android:name="horizonos.permission.HEADSET_CAMERA"/>` and
  `<uses-feature android:name="horizonos.feature.HEADSET_CAMERA" android:required="false"/>`.
  Use `required="false"` so BitBrowser still installs on headsets without the cameras.
- **Devices:** Quest 3 and 3S, Horizon OS v74 or later, with passthrough on.
- **Frames:** Camera2. The two passthrough cameras are picked out by Meta's vendor tags
  `com.meta.extra_metadata.camera_source` and `com.meta.extra_metadata.position`. The page read
  gives no resolution or frame rate; Meta's native overview, not read yet, has them.
- **Rules:** Meta's Developer Data Use Policy counts camera images as Device User Data. BitBrowser
  keeps frames in memory only, decodes them on the headset, and never stores or sends one. Only
  the decoded text goes to the page.

Not yet known: whether Horizon OS gives the camera to an app while its OpenXR session is running.
The first build should try that before anything else.

## Decoding the QR code

- **Meta's "Scanner API" is not a QR decoder.** The page is a write-up of the Spatial SDK's
  Scanner showcase sample: a `CameraController` wrapper with ML Kit object detection, marked
  deprecated in its repository. It's tied to the Spatial SDK and doesn't read codes. Not used.
- **Chromium's `BarcodeDetector` doesn't help either.** On Android it calls Google Play
  Services, which the Quest doesn't have. On desktop Chrome it uses a closed library.
- **Recommended: zxing-cpp** (Apache-2.0, C++, decodes QR from a grey image). It would go in
  BitBrowser's native code next to the camera reader. The alternative is ZXing's Java core
  (Apache-2.0, about 0.5 MB), which is simpler to add but slower.
- Either one is a new dependency to download, so it waits for the owner's yes (the no-downloads
  rule). Its licence would go in Settings › Licences.

## The scan channel: how BitLogin's page asks and gets the text

BitLogin's spec is bitlogin PR 176, docs/phone-shows-the-code.md, section Q2. The scan goes only to
BitLogin's own top-level `/headset/` page: never to a world, never to a frame, and never by
`postMessage`. The channel is this:

- **The call:** `window.nswp.scanCode()`, a function on the bridge BitBrowser's engine puts in
  pages (chromium 0002). It returns a promise. That promise resolves with the QR code's text, as
  a string, or with `null` if the scan was cancelled (Menu button), timed out (60 s) or the camera
  was refused. Nothing else carries the text: no event, no message, no storage.
- **Where it exists:** the function is only defined in the top-level document of
  `https://bitlogin.network/headset/` or `https://login.bitportal.network/headset/` (exact
  origin, path starting `/headset/`, `/device/` or `/connect/`; `/device/` from chromium 0035).
  Anywhere else, including frames inside those pages,
  `window.nswp.scanCode` is `undefined`. So a page can test for the channel with
  `typeof window.nswp?.scanCode === "function"`, and use the typed code where it's missing (Q7).
- **Checked twice:** the renderer only defines it for those documents, and the browser process
  checks the frame's committed address again before opening the camera. A request from anywhere
  else is refused without touching the camera.
- **Who can call it:** only the page itself. A world that opened the page can't reach into it
  (another origin), and a `postMessage` from the world never starts or answers a scan. BitLogin's
  page also checks its own origin, as its spec says.
- **When:** only after a press on the page (a user gesture), so a page can't start the camera
  unseen. One scan at a time; a new call cancels the one in progress and resolves it `null`.
- **Stopping it (chromium 0036):** `window.nswp.cancelScan()`, on the same pages, stops the page's
  own scan: the camera closes and `scanCode()` resolves `null`. It returns `undefined` and does
  nothing if the page has no scan running. No reason is shown on screen.
- **Permission:** the headset's camera question is asked the first time a scan is asked for,
  never at launch. A no is kept, and later scans resolve `null` until it's allowed in Settings.
- **Only text:** the page gets the code's text, never an image. The browser reads only QR codes.

## Seeing the phone while scanning

- **On the flat browser:** Wolvic already has passthrough (OpenXRPassthroughStrategy,
  XR_FB_passthrough). During a scan, the room behind the window is shown, with a frame in front of
  the visitor: "Hold your phone's code here".
- **Inside a world:** the world draws its whole view, so passthrough has to go over it. The plan
  is a passthrough window (an XR_FB_passthrough layer with its own shape), drawn by the browser in
  front of the world during the scan. The world stays in VR, with "visible-blurred" as for other
  browser panels. Whether Horizon OS composites an app's passthrough layer over an immersive
  WebXR session is the second thing the first build must try.
- The scan ends by itself once the code is read, or by the Menu button. Passthrough goes away and
  the world carries on.

## Order of work

The owner said yes to building this (2026-12-14, via the Orchestrator).

1. A test build that only opens the camera, both flat and during a world, and logs one frame's
   size. This answers the first unknown. It's wolvic 0037: a debug build made with
   `-PbitbrowserCameraSpike` asks for the camera once, then probes in the browser and during each
   world, logging lines tagged `BitBrowserCamera` (and `camera` in the test log) that end in
   `RESULT yes` or `RESULT no`. Frames are measured and closed at once: only numbers are logged.
2. Decoding and `nswp.scanCode()` on the flat browser. **Built, 2026-12-15** (chromium 0029,
   wolvic 0057; the decoder in wolvic 0061):
   - **The engine:** `window.nswp.scanCode()` is defined only on BitLogin's headset page
     (`nswp_scan.cc`). The browser process checks the committed address, the page being shown and
     the press again, keeps one scan at a time, and tells the app when the asking page goes.
   - **The app:** `BitBrowserQrScan` checks the address a third time, asks for the camera the
     first time a scan is asked for (a no is kept until Settings, Privacy, Forget answers), shows
     the room (passthrough) with "Hold your phone's code in front of you", and reads the
     passthrough camera's grey plane frame by frame. Back cancels; 60 s ends it; the asking page
     leaving ends it.
   - **What's logged:** only `scan` lines saying whether a code was read and its length, never
     the text. No frame is kept, saved or sent.
   - **The decoder is ZXing's Java core 3.5.4** (`BitBrowserZxing`, wolvic 0061; Apache-2.0,
     `com.google.zxing:core`, no runtime dependencies; the owner's yes, 2026-12-15). QR only,
     dark-mode codes too, trying harder for a small code at an angle. Named in the licences
     text. `BitBrowserZxingTest` reads real codes made by ZXing's writer.
   - Tests: `BitBrowserQrScanTest` (the page rule, the text rule, reading the grey plane).
   - `/connect/` beside `/headset/` (chromium 0030, wolvic 0058, BitLogin's PR 195).
   - **Check 91 without build E** (wolvic 0059): a dev build with the test log on runs build E's
     probe once a launch, on the first world entered, once the camera was allowed at a scan. The
     same `camera … RESULT yes/no` lines.
   - **The trial** (chromium 0031, wolvic 0060): a debug build made with
     `-PbitbrowserScanTest=<https origin>` lets a stand-in BitLogin served on the test runner
     (never live) scan from its `/headset/` and `/connect/`, and reads `scan-picture.png` from the
     app's files in place of the camera. Live BitLogin is checked only by the owner on his Quest.
3. The passthrough window inside a world.
