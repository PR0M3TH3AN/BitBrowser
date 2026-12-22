# `nswp.load(what)`: how hard the headset is working, for our own pages

Chromium 0048 and wolvic 0131, 2026-12-21. Not tried on a Quest yet.

Our worlds' speed tests and debug logs need to say what the headset was doing at
the time. A page can't see that, so it asks the browser.

```js
if (window.nswp?.can("load")) {
  await nswp.load("start");           // true, or null if it can't
  // ... the test, 2 seconds to 10 minutes ...
  // Optional, as each part of it ends: { frameParts } = await nswp.load("step")
  const { browserBuild, load, frameParts, vr } = (await nswp.load("end")) ?? {};
}
const now = await nswp.load("now");   // one reading, at most every ten seconds
const { device } = (await nswp.load("device")) ?? {};   // "Quest 3S", at once
```

## Who may ask

The top page of an address in `kLoadPages` (`wolvic/bitbrowser/nswp_gpu_time.h`),
exactly, over https. Anywhere else, frames included, `nswp.load` is `undefined`
and `nswp.can("load")` is `false`. The browser checks the address again. A
sign-in, approval or checkout screen simply doesn't ask.

One `load` call at a time, and one test at a time (`nswp.gpuTime` is separate, and may run during a test): a new `"start"` takes the place of
the one before, in any tab. A page that goes takes its own test with it, and no other's (chromium 0051). `null` is the answer to
`"end"` without a start or after another page's, to `"now"` too soon, and to anything else.

**A test with parts**, such as a load that rises every five seconds: call
`"step"` as each part ends. It answers at once with `{frameParts}` for the frames
since the last `"step"`, or the start, while `load` goes on for the whole test.
`"end"` then gives `load` and `vr` for all of it, and `frameParts` for the last
part. Wait for each answer before the next call. `"end"` takes about 0.4 seconds.
`"step"` with no test open is answered `null`.

**Which headset**: `"device"` answers `{device}` at once, during a test too, and
changes nothing about it (chromium 0050). `device` is `"Quest 3S"`, `"Quest 3"`,
`"Quest Pro"`, `"Quest 2"`, or `null` for any other. The whole answer is `null` in
an older build, so `nswp.can("load")` doesn't say whether it is there. It is for the person to read
beside their result; our pages don't send it to BitPulse. No other site can ask,
and the user agent still names no headset.

## The answer

`{browserBuild, load, frameParts, vr}`. Any of them may be `null`, and so may any
figure: not known, never 0 for it.

**`browserBuild`**: the build's name, without the version number before it.

**`load`**, of a whole test: `[middle, highest]` pairs, except the clock, which is
`[lowest, middle]`, since a falling clock is what explains a slow run. From
`"now"` there is no `seconds`, and each pair is one number.

| Field | What it is |
|---|---|
| `seconds` | one-second readings it comes from, 2 to 600; fewer than 2 and `load` is `null` |
| `gpuPct`, `cpuPct` | how busy each was, 0 to 100 |
| `gpuMHz` | the graphics chip's clock |
| `gpuMs` | graphics time a frame, in hundredths of a ms |
| `ramUsedMiB` | always `null`: only one of the browser's processes could be read |
| `ramFreeMiB` | what the headset has left, at the end |
| `heat` | `none`, `light`, `moderate`, `severe` or `critical`, at the end |
| `slowed` | always `null`: not told apart from other reasons for a slow clock |
| `battery`, `charging` | percent, in tens; and whether it is plugged in |
| `stale` | frames shown again, added up; `null` if a second is missing, and from `"now"` |
| `dropped` | always `null`: the headset's line doesn't say |

**`frameParts`**, from `"step"` and `"end"`: where a frame's time goes on its way to the
headset. `[middle, 95th percentile]`, in hundredths of a ms, over the frames the
page drew in VR; `null` under 20 of them.

| Field | From | To |
|---|---|---|
| `frames` | how many it comes from | |
| `frameMs` | the page has its frame data | it has the next one's |
| `pageMs` | the page has its frame data | its frame comes back |
| `commandsMs` | its frame comes back | the GPU process has run its commands |
| `copyMs` | that | the frame is copied to the headset side's surface |
| `askMs` | that | the page asks for its next frame, and this one is offered to the headset side |
| `waitMs` | the headset side is told of the frame | it has taken it |
| `wakesMs` | part of `waitMs`: how late the headset side and the engine woke, together | |
| `paceMs` | part of `waitMs`: inside the headset's own wait, `xrWaitFrame` | |

These are times on the processor. `commandsMs` and `copyMs` are not how long the
graphics chip draws: that is `gpuMs`. One frame's parts add
up to nearly its `frameMs`; their middles need not add up to its middle.
`askMs` is the page's time, not the hand-off's. A long `copyMs` means waiting for a
free buffer, since giving the order to copy costs almost nothing. `waitMs` takes in
the headset's own pacing: read it beside `gpuMs`. Long, with `gpuMs` near the frame's
time, the graphics chip is behind; long with `gpuMs` well under it, it is the
hand-off.

What `waitMs` is made of goes to the log as each part of a test ends, as one line, "BitBrowser wakes" (chromium 0052,
wolvic 0139). Two of them are in the report: "both wakes" as `wakesMs` and "headset's wait" as `paceMs`,
both `null` under 20 such frames, or with any overlapped frame in that part. What is left of `waitMs` is roughly the
shell's own work. Middle and 95th percentile in ms, today's way only, not overlapped frames:

- **shell wakes**: from the frame being offered to the headset side running again. Only frames it was already
  waiting for.
- **until the headset's wait**: from there, or from the offer if it wasn't waiting, to calling `xrWaitFrame`. Long, with
  few frames waited for: the shell was still busy.
- **headset's wait**: the time inside `xrWaitFrame`, every frame.
- **position sent**: from there to the next position going out.
- **engine wakes**: from there to the engine's thread having it. The shell stamps before it takes the lock on the
  shared memory, so waiting for that lock counts here too.
- **both wakes**: the shell's and the engine's together, frame by frame. A frame the shell wasn't waiting for counts
  the engine's alone.

Late wake-ups are worth acting on from about 2 ms in both together, and not under 1 ms.

**`vr`**, from `"end"` only, the middle reading: `hz`, the rate the headset itself says
it is running for (the 72 in its line's `FPS=69/72`), not what BitBrowser asked for;
`foveationLevel`, the headset's own level, 0 for none, not a percentage; `cpuLevel`
and `gpuLevel`, its levels too; `cpuMHz` as `[lowest, middle]`; and
`busiestCorePct` as `[middle, highest]`, which shows one full thread when
`cpuPct`, over all cores, looks easy. `overlapFrames`: whether this VR session began with
"Overlap frames in VR worlds" on ([overlap-frames.md](overlap-frames.md)); `null` if not known.
`positionAgeMs`, last: `[middle, 95th percentile, average]` in hundredths of a ms, from when BitBrowser read the head and hand
position a picture was drawn for to when the headset's software said that picture would be shown. Predicted by the
headset, not seen on its screen, and measured the same with overlapped frames on and off. One figure a new picture, over
the whole test. With the switch off, a world that takes more than 250 ms over a frame makes the shell go a round without
it; the figure still counts from the position the page really had. The picture after a skipped frame isn't counted: the
shell can't tell which position it had. `null` under 20 of them, or if a figure is outside 1 to 65535. Three numbers
or `null`, never two. The average is for comparing two runs of the same test, on and off, beside the middle: the
headset's times come in whole refreshes, so a middle moves by 13.9 ms or not at all. One long stall pulls the average,
and a few can take it above the 95th percentile.
Limits: `hz` 1 to 240, `foveationLevel` 0 to 9, the other levels 0 to 20,
`cpuMHz` 1 to 10000; a figure outside them is `null`.

## Where the figures come from

The headset's VR software writes one line a second to the app's own system log
under the tag `VrApi`, and Android says the memory, heat and battery. BitBrowser
reads that log only between a start and an end, or for one reading, and only its
own process's lines with that tag, which a page's console can't write. The parts
of a frame are timed only during a test. Nothing of a page's test is kept, logged or sent: the page gets the
answer. BitBrowser's own reports use the same clocks ([speed-reports.md](speed-reports.md)).

`sh tests/steps/test.sh <patched chromium/src>` checks the parts of a frame, and
`sh tests/headset/test.sh` the headset's name, and `sh tests/load/test.sh` whose test it is.

## To check on a Quest

- That `"device"` gives the headset's own name: it comes from Android's model name.
- That the headset writes the line on a build with the debug log off. It has only
  been seen with the log on. If not, `load` holds no more than what Android says.
- That a test's own cost can't be seen: the same scene with and without one.
