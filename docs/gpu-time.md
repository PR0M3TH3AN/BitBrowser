# `nswp.gpuTime(seconds)`: how hard the headset works, for our own speed tests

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
| `seconds` | whole one-second readings that counted, 2 to 30 |
| `gpuMs` | graphics time a frame, the middle reading, in hundredths of a ms |
| `gpuMsHigh` | the 95th percentile of the readings; `null` under 20 of them |
| `gpuMHz` | the graphics chip's clock, middle reading |
| `gpuPct`, `cpuPct` | how busy each was, 0 to 100, middle reading |
| `stale` | frames the headset had to show again, added up |
| `route` | `"base"` or `"projection"`: the layer the world draws on |
| `width`, `height` | one eye's drawn size |
| `samples` | 1, 2 or 4; `null` on a projection layer, where the page chooses |
| `resolve` | how smoothing becomes one picture: `"inPlace"` in the chip's own memory, or `"copy"` |
| `foveation` | softer edges asked of the driver: 0 off, 1 low, 2 medium, 3 high, or `"refused"` |
| `foveationDriver` | what the driver holds for the world's picture: that level, or 0; `null` while off |
| `foveationTest` | how much of a fine pattern was left at the edge of a test picture, in percent; 100 is nothing saved; `null` while off or not known |
| `backend` | `"opengles"`, `"vulkan"` or `"other"` |
| `readings` | each second in order: `{gpuMs, gpuPct, gpuMHz, stale}` |

Each reading is itself an average over one second, so `gpuMsHigh` is a slow
second, not a slow frame. Compare `gpuMs` only between runs at a like `gpuMHz`:
the headset changes the clock, and the same work takes longer at a lower one.
`route`, `width`, `height` and `samples` describe the last frame sent; with more
than one layer in a frame they are `null`.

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
