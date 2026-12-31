# `nswp.gpuTime(seconds, copyTrial = false)` measures how hard the headset works

Chromium 0044 and wolvic 0122, 2026-12-21. Not tried on a Quest yet.

Our worlds' speed tests need the time the graphics chip spends on a frame.
WebGL's own timer isn't usable for that on the headset, so the page asks the
browser, which reads the figures the headset already writes once a second.

```js
if (window.nswp?.can("gpuTime")) {
  const figures = await nswp.gpuTime(20); // 1 to 30 whole seconds, in VR
}
```

## Who may ask

The top page of an address in `kGpuTimePages` (`wolvic/bitbrowser/nswp_gpu_time.h`),
exactly, over https. Now: `https://forge.bitblocks.network`. To allow another,
add it there. Anywhere else, frames included, `nswp.gpuTime` is `undefined` and
`nswp.can("gpuTime")` is `false`. The browser checks the address again.

## The answer

`null` when there is nothing fair to say: not in VR or VR ended, a panel or the
loading door of BitBrowser's was up at any time in the call, fewer than two
readings, seconds that aren't a whole number from 1 to 30, or a call already
open. Otherwise an object. Any value may be `null`: not known, never 0 for it.

| Field | What it is |
|---|---|
| `copyTrial` | true only during the requested timer-off and clear trial, false for an ordinary call |
| `seconds` | whole one-second readings that counted, 2 to 30 |
| `gpuMs` | graphics time a frame, the middle reading, in hundredths of a ms |
| `gpuMsHigh` | the 95th percentile of the readings; `null` under 20 of them |
| `gpuMHz` | the graphics chip's clock, middle reading |
| `gpuPct`, `cpuPct` | how busy each was, 0 to 100, middle reading |
| `stale` | frames the headset had to show again, added up |
| `readings` | each second in order: `{gpuMs, gpuPct, gpuMHz, stale}` |
| `route` | `"base"` or `"projection"`: the layer the world draws on |
| `width`, `height` | one eye's drawn size |
| `samples` | 1, 2 or 4; `null` on a projection layer, where the page chooses |
| `resolve` | the base layer's smoothing path, `"inPlace"` for an implicit resolve or `"copy"` for an explicit blit |
| `foveation` | softer edges **asked** of the driver, not what it did: 0 off, 1 low, 2 medium, 3 high, 4 through 7 beyond that (only through `testSofterEdges`), or `"refused"`; `null` when not known |
| `foveationDriver` | what the driver took for the world's picture: that level, or 0; `null` while off, and when it took the setting but didn't confirm it |
| `foveationWhy` | what went otherwise on the way there, a sum of the numbers below, 0 to 65535; 0 is all taken and confirmed; `null` while off or not known |
| `foveationTest` | how much of a fine pattern was left at the edge of a test picture, in percent; 100 is nothing saved; `null` while off or not known, and at low when nothing was saved there, for a driver may round low up to whole |
| `pointTest` | how wide a point came out at that edge, in percent of its right size; 400 is four times or more; `null` while off or not known |
| `interrupted` | restores attempted while drawing, in hundredths per picture. See below for the sample window and limits. |
| `pictures` | 39 for a complete base-layer sample, otherwise null along with the next four counts |
| `targetReturns` | pictures with a return to XR drawing after drawing elsewhere |
| `flushBetween` | pictures with a flush or finish between XR draws |
| `depthBeforeBreak` | split pictures with full depth discard before a break |
| `splitPictures` | pictures with either a return or a flush, counted once |
| `backend` | `"opengles"`, `"vulkan"` or `"other"` |
| `backendPath` | observed `"angle-gles"`, `"angle-vulkan"`, `"native-gles"`, `"vulkan"`, `"software"`, `"other"` or null |

Each reading is itself an average over one second, so `gpuMsHigh` is a slow
second, not a slow frame. Compare `gpuMs` only between runs at a like `gpuMHz`:
the headset changes the clock, and the same work takes longer at a lower one.
`route`, `width`, `height` and `samples` describe the last frame sent; with more
than one layer in a frame they are `null`.

One second can't be asked for with success: two whole one-second readings have to fit inside the call, and they begin when
the headset likes. Ask for at least 3 for the picture's facts alone, `samples` and `resolve` among them. On Android,
the base layer permits four samples only on the implicit path. This tells us which commands the engine sent.
The driver can still move data out of tile memory. Both paths still hand the picture to the app.

## Reading the interruption counter

On the shared base layer, Chromium 0062 resets the counter at the first picture start after the request,
measures pictures 2 through 40, and reads it at the start of picture 41. Allow time for all 41 starts.
The first must arrive within two seconds. A new request resets the reading, so let each call finish.
The validating decoder and an unfinished sample give `null`. Zero means a completed sample saw no events.

The passthrough decoder counts each call to `MakeCurrent` during a marked picture that finds its context
or drawing surface no longer current. Divide the event count by 39, multiply by 100 and round down.
One event in the whole sample gives 2. Two events every picture give 200. The rate tells us neither
how many distinct pictures were affected nor the time lost.

A positive reading alone cannot establish that the driver stored and reloaded a picture. Changing
framebuffers in the same context, GPU scheduling and the app's own drawing can all escape the counter.

## Why the driver didn't take softer edges

`foveationWhy` combines the following codes for each strength. The last part of each line says whether the driver still took the setting.

* **1** — an error instead of the features the driver has (yes).
* **2** — it says it can't soften this picture (if setting it worked).
* **4** — it has no scaled tiles, so it was asked without them (yes).
* **8** — an error instead of how many points to look at it has (yes).
* **16** — fewer than two such points (only with both set).
* **32** — switching it on failed, at least with scaled tiles (if the plain way worked).
* **64** — setting the least detail failed (no).
* **128** — setting one of the two eyes' points failed (no).
* **256** — setting one of the driver's further points failed. Full detail everywhere is likely then (yes).
* **512** — an error when asked what it holds (not known).
* **1024** — it says it holds nothing, after no error (not known).
* **2048, 4096, 6144, 8192** — the first error among wrong name, wrong value, not allowed now, any other (one of them).
* **16384** — this GL doesn't offer it at all (no).
* **32768** — the setting never reached the picture (no).

**In 2026-12-30-speed and 2026-12-30-nospeed, `foveationDriver` 0 with `foveationWhy` 32768 says nothing.** ANGLE turned the
question down, and the engine read that as "never sent", whether the driver had the setting or not. Builds before them
have the same fault, so their `foveationDriver` 0 says nothing either. Mended with chromium 0069 and angle 0003:
a question that is turned down now gives `null` and 512.

**Chromium 0071.** A refused framebuffer leaves both the driver reading and
the reason unknown. Older builds returned a hardcoded zero here without
asking the driver. A missing reply to the texture query also stays unknown.
An actual negative reply, for example a missing extension, still returns zero.

WVR starts with the device's recommended stereo size. A scaled layer can
request a different size through UpdateLayerBounds while a picture is in
flight. Skip foveation on an image of the wrong size and wait to check the
first matching image. An incomplete matching framebuffer disables foveation
for this layer at this size. Failure only at private strengths leaves the
visitor's own settings alone. Neither failure disables other worlds.
The separate synthetic pattern and point readings for each level also
require matching dimensions, sample count and both optical centres.

For diagnosis compare fresh full-size and 75% sessions with identical
smoothing and route. A “waiting for matching image and layer” log reports
the two sizes. A subsequent “framebuffer status” log includes the status,
reset, size, samples and level. Only a real incomplete status on a matching
image without a context reset establishes a framebuffer refusal. This
does not identify the incompatible attachment. No new page fields.

Whatever it says, only `foveationTest`, `pointTest` and the graphics time together show that something was saved.

## Softer edges for the length of a test

```js
if (nswp.can("testSofterEdges")) {
  nswp.testSofterEdges(2);    // 0 off, 1 low, 2 medium, 3 strong; 4–7 further; true if it took
  // leave out a second, then await nswp.gpuTime(5)
  nswp.testSofterEdges(null); // the visitor's own choice again
}
```

Chromium 0070 adds **6** and **7** to this private test. Both require a recent single base layer without
an explicit resolve copy. No visitor setting changes. A rejected request returns false. Always restore
with `nswp.testSofterEdges(null)` in a finally block, including after interruption or rejection.

Each eye keeps its own straight-ahead centre. The horizontal gain doubles on the side-by-side texture
because each eye occupies half the width. The area parameter stays .25 and the minimum density .125.
The model gives a full-rate radius of sqrt(1.25)/gain in units of one eye's half-width. Driver tiles can
change this. These radii are predictions.

| Level | Gain in one eye | Full-rate radius |
|---|---:|---:|
| 3 | 2.50 | .447 |
| 4 | 3.25 | .344 |
| 5 | 4.00 | .280 |
| 6 | 5.00 | .224 |
| 7 | 6.00 | .186 |

For each candidate B, compare 5/B/B/5 on ANGLE GLES with identical lamps, scene, eye sizes, refresh,
resolve, smoothing, Overlap and GPU clock. Let the switch settle before each reading. Check the centre,
text and thin lines sideways with each eye, then repeat moving the head. Stop on visible blur, shimmer,
wrong centres, stale pictures or discomfort. Record the paired GPU times and delivered frames separately.

A true return only schedules a request. Verify that `foveation` and `foveationDriver` both equal the candidate,
that `foveationWhy` is present and clear of bits 64, 128, 256, 512, 1024, 16384 and 32768, and review any
other notes. The driver confirms its enable bit. The reported level accompanies that bit and is not a
measurement of the gain it used. A zero, unknown or refused result cannot establish the candidate worked.
The edge pattern and point are drawn on a separate texture. Look for repeatable time savings on the
actual scene too. A narrow test with an incomplete framebuffer switches off the narrow levels in that
drawing buffer. The visitor's ordinary choice remains usable after reset.

Offline checks in `tests/foveation/test.sh` exercise simulated drivers and the Blink session clock.
Real hardware evidence for 6 and 7 is still pending.

Only the pages above have it, and only while they draw a world in VR; else it says `false`. It takes the place of the
visitor's switch, which stays as it is, from the next picture on. A page that asks for less with `fixedFoveation` still gets
less. It ends with `null`, when the page goes and when VR ends. Ten minutes after the first setting it ends
for the rest of that visit, and so it does when the visitor changes their switch once a test began, between two parts too;
from then on the call says `false`. After a `null`, the next setting begins a new ten minutes.

The test picture behind `foveationTest` and `pointTest` is drawn once for each strength in a page's process and holds the
page up for a moment: right after `testSofterEdges`, or else at the start of the first `gpuTime` at that strength.

## Where the figures come from

The headset's VR software writes one line a second to the app's own system log
under the tag `VrApi`. BitBrowser reads that log only while a call is open, and
only its own process's lines with that tag, which a page's console can't write.
A second with no time, or one over 600 ms, is dropped. Only seconds wholly
inside the call count. Nothing is kept, logged or sent: the page gets the
answer, and that is all.

## To check on a Quest

- In VR on an allowed page, `await nswp.gpuTime(10)` gives about 9 readings and
  a `gpuMs` near the App time of the headset's own performance panel.
- Opening the BitBrowser menu during a call makes it `null`.
- That the headset writes the line on a build with the debug log off. It has
  only been seen with the log on.

## Breaks between XR draws (Chromium 0066)

On the same private gpuTime path, `pictures` is 39 for a complete shared base
sample. The following fields count **pictures affected**, once per category
per picture, even when it happens twice. Divide each by `pictures` for its
fraction. Missing, incomplete or unsupported gives null. Zero is measured.

* `targetReturns` means XR draw, draw elsewhere, further XR draw.
* `flushBetween` means flush or finish between two XR draws.
* `splitPictures` is their union.
* `depthBeforeBreak` counts split pictures with a full depth discard command
  for that XR target since the preceding XR draw and before a break.

The target is marked after the engine's full clear. A bind without a draw,
setup and the final handoff don't count. These are submitted commands, not
proof of driver acceptance, internal driver flushes or GPU memory traffic.
The context restore rate keeps its old units. The same scalar read carries
all counters. A window with a missing XR draw or over 837 restores is invalid.
Run `sh tests/pixels/pictures.sh <patched chromium/src>` offline.

## Vulkan for worlds (Wolvic 0287 and Chromium 0067)

Developer Options → Vulkan for worlds → restart. This requests ANGLE on
Vulkan for **one app launch**. It is a process startup choice, so use that
launch for the test alone. A normal launch adds no graphics switches.
Cancelling the restart disarms the request. The browser must delete the local
marker in its no-backup directory before it sets either switch. A failed
deletion leaves normal startup in effect. If Android kills the app before
deletion, the request is still pending and Vulkan has not been selected.
A kill after deletion leaves the next launch normal, even before the
renderer starts. A startup crash needs no recovery through Settings.
A successful trial also expires on exit.

Check `backendPath` on a valid private gpuTime response. It comes from the
observed renderer in Chromium GPUInfo, never from the switch. Expect
`angle-gles` then `angle-vulkan`. Reject `native-gles`, `vulkan` without ANGLE,
`other`, `software` or null for this comparison. The existing `backend`
vocabulary is unchanged. No raw renderer string is exposed.

See [ANGLE debugging tips](https://chromium.googlesource.com/angle/angle/%2Bshow/2a2cb53815aa20fb87d0e5df066eb494d5ea3f64/doc/DebuggingTips.md)
and [Chromium switch definitions](https://chromium.googlesource.com/chromium/src/+/main/ui/gl/gl_switches.cc).
For this build, check ui/gl/init/gl_factory_android.cc and gl_display_initializer.cc
for Android passthrough selection. No driver restrictions are overridden.
Run `sh tests/pixels/backend.sh <patched chromium/src> <patched wolvic>` with a JDK.

## One copy experiment (Chromium 0068 and Wolvic 0288)

Build these **together**. The private Forge call `nswp.gpuTime(20, true)`
skips the shell's sampled eye timer and clears the SurfaceTexture destination
before the same full overwrite. Only literal true opts in. The usual
one-argument call keeps normal drawing. The existing top-level address,
visibility, single-reader and duration checks still apply. No extra GPU query.
The shell publishes the choice with the pose. It releases it at completion,
cancellation, panel, crossing or VR exit, with a 35-second native backstop.
`copyTrial` in a successful answer reports the selected test, not a hardware
counter. Keep the same fences, swaps, coordinates, eye count and source.
A win belongs to the pair until a separate test can distinguish the parts.

[Meta’s tile pass guidance](https://developers.meta.com/vr/documentation/native/android/po-advanced-gpu-pipelines/)
describes early flushes from timer queries and why a complete initial clear
can avoid a load. [Qualcomm’s Adreno examples](https://www.qualcomm.com/developer/snapdragon-game-toolkit/samples)
cover unnecessary GMEM loads and stores. A recorded split is evidence of
command order only. No driver traffic is inferred.

### Two X10 visits

In the joined Forge, open /x10/ in VR and choose **Test the new engine** in
Travel. The first visit includes the nine softer-edge turns on ANGLE GLES.
The second uses Vulkan for worlds for one launch. Both visits finish with
the same four copy turns, softer edges off. The observed path decides which
sequence runs. A pause repeats just the unfinished step.

### Standalone copy check

For a private test build import `visit` from `tests/pixels/control.mjs` on
the existing authorized page. This helper has no network or storage calls.
Use the same build, stationary Control room view, lamps and detail. Set
Overlap and Softer edges off, 72 Hz, 1680 × 1760 per eye, 4× inPlace.
The host passes a function that stays false after any interruption, view
change, hidden tab or settings drift. Verify Overlap separately in the
session settings. The gpuTime answer alone does not carry it.

1. Start normally, warm for 15 s and call `visit('angle-gles', stillValid)`.
2. Choose Vulkan for worlds and restart. Repeat with the same 15 s warmup
   and `visit('angle-vulkan', stillValid)`. Quit to restore normal startup.

Each visit runs normal, test, test, normal for 20 s each. Allow about
100 s with warmup, maximum 139 s with four 31 s timeouts under a running
clock. Stop if the path is wrong or the world is unstable. For each block
use the middle reading after dropping the first two and last seconds.
Require matched clocks, both pair spreads below 3% of their means and both
GPU reductions at least 2 ms and greater than the sum of the two absolute
repeat spreads. Reject worse frame delivery, visual changes, tracking
issues or mismatched conditions even with a numerical win. Inspect all
four counter windows. Two cold launches screen for a backend difference
only. They cannot reverse the order of the backend choice.

Run `sh tests/pixels/copy.sh <patched chromium/src> <patched wolvic>` and
`node tests/pixels/control-test.mjs` offline. Use the Chromium shell build,
including CHROMIUM=1 for the shared-state layout test.
