# How worlds run and pages load

With chromium 0053 and wolvic 0142 BitBrowser measures two things by itself and tells BitBlocks: **a minute in a world**
(`stretch`) and **a page that loaded** (`loading`). Menu › Settings › About & help › Last speed reports shows the newest
of each, every value in it, and whether it has gone.

**It is on** since wolvic 0151. Nothing is measured, written or sent while `BitBrowserReports.OPEN` is `false`. The switch, the notice and
what other builds start with are those of [last-exit.md](last-exit.md). Measuring begins with the start after the notice.

## When

- **A world in VR:** the half minute after it draws belongs to its page's `loading` report. Then a minute, and another at
  most every ten minutes, six a day, also after BitBrowser was closed and opened again (wolvic 0150, `SpeedDay`).
- **A minute is dropped** if anything of BitBrowser's comes over the world (menu, question, Airlock, panel), a door opens,
  VR ends, the headset comes off, the address leads to another place, the screen's rate changes, or the page runs a speed
  test of its own.
- **A page:** every one opened, twenty a day. Its report ends after VR's first half minute, or when the page goes.
- **Nothing is written or sent while a world is measured.** Reports wait in memory, then in a file, and go one by one 10
  seconds after VR or 20 seconds after a start, and none is started in VR. After three days without an answer they are deleted.
- **Off** means nothing is measured, and what waits is deleted. Figures of a minute that come after it are thrown away.

## What it costs

Read from the code, not measured on a Quest. **With reports off, or on with no minute running,** each frame of a world does:

- in the page's process, one copy of three numbers and a comparison of them, of a flag and of the time, which was read there
  before too (`FrameDone`);
- in the app, one load and comparison of the screen's rate (`SetPeriod`);
- at the engine's marks, the one flag that was read there before (`WvrFrameSteps`).

No lock, no memory, no message, no file. As a world begins, or its size or samples change, one small message goes from the
page's process to the browser's, also with reports off; it stays in memory.

**While a minute runs,** the marks also take a lock and write numbers into room made beforehand.

## Where

`SpeedPlace` turns the address into one word and the address goes no further. Our own worlds have a name, by exact https
address. BitPortal's other pages and every other site are `other`; their times are rounded to a tenth of a second.

**Nothing at all,** not even as `other`: private windows, `bitlogin.network`, `login.bitblocks.network`,
`bitunlock.network`, and `/account/`, `/agents/` and `/computers/` on `portal.bitblocks.network`. Both ends of a load and
of a minute are checked. A shop's own page with a checkout in it can't be told from any other page: it is `other`.

## What is in them

Both: the day in UTC, version and build, headset model, Android's version, the place, whether it is this headset's first
of the day, a random number new for each report. **Never:** an address or title, the time of day, a name, key or account,
anything typed or said, or a number for the headset or the person.

- **`stretch`:** the picture's size, samples and backend, the parts of a frame as in [headset-load.md](headset-load.md),
  how many frames were held for 1, 2, 3 and 4 or more refreshes, the longest stop, which part was the slowest in the late
  frames, the age of hands and head, free and used memory, heat, charging, and roughly how long the visit to VR has been.
  Last comes `keptPage` (wolvic 0151): whether the menu left a page open, hidden, beside the world: `none`, `kept`,
  `sameProcess` (it shares the world's engine process, so its work can hold the world up), or `null` when that isn't
  known or changed within the minute. Today it can only be Agents. **No web page may ever learn it:** it would tell any
  site who uses Agents.
- **`meter`:** only every fifth minute also reads the headset's own line a second (chip load, clocks, stale frames), which
  takes a helper program whose cost on a Quest isn't known. Comparing the two groups shows it.
- **`loading`:** how it was opened, whether it arrived, and the times to the answer, the first picture, the end of
  loading and VR's first picture after the press; then the longest stop and the late frames in VR's first half minute.

A value that isn't known is `null`, never 0. A pair whose usual figure is above its high one is left out
alone. If the counts of frames don't agree with each other nothing goes.

The page on the headset starts with what a report comes to (pictures on time, the longest stop, pictures a second, or how
long a page took), worked out from the report itself. Those lines aren't sent.

## Tests

`SpeedReportsTest` has every field in order, the places, the timing and what waits. `sh tests/steps/test.sh <patched
chromium/src>` checks the engine's counting. None of it has run on a Quest.
