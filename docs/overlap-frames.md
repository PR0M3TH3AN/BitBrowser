# Overlapped frames

Chromium 0049 and wolvic 0135, 2026-12-22. Off by default. Not tried on a Quest.

**Overlap frames in VR worlds**, in Developer settings, read as each VR session starts.

## What it does

The usual way, a page starts its next frame only when the headset side has taken its last one. The processor and
the graphics chip take turns, so a scene that needs 12 ms of each can't make a frame every 13.9 ms.

Overlapped, the page starts its next frame while the last one is still being drawn. The price is about one more
frame between where the head was and what is seen. The headset turns the finished picture to where the head is now,
as it always does, but hands and nearby things can trail more.

## The rules

- Every head position and every picture has a number. A picture is shown with the position it was drawn for, and says
  itself which one it is.
- At most one frame is being drawn and one waits. The page waits otherwise.
- A position is asked for as far ahead as the last five pictures took, by their median: 1 to 6 refreshes.
- "Fetched" is said once the picture is out of the queue; only then is the next one copied. One that isn't shown still
  leaves the queue.
- No position is given while the headset says not to draw.
- The usual way comes back while a menu, a question or a loading door covers the world.

## With it off

Each frame goes the way it did. `sh tests/overlap/test.sh <patched chromium/src> <patched wolvic>` compares what the
engine and the shell say to each other with a record made before the change: `today.txt` and `shell-today.txt`. The
OpenXR part (`DeviceDelegateOpenXR`) has no such record. Its `StartFrame` was split in two with its lines unchanged.

With it on, the same test runs 10,000 random orders of events, five deliberate faults, and 300 visits with real
threads under a thread checker.

## Speed tests

`frameParts` ([headset-load.md](headset-load.md)) means something else with it on: one frame's parts still follow each
other, but the next frame's `pageMs` runs during them, so together they can be more than `frameMs`. `pageMs` leaves
out the wait for the last copy, `askMs` is close to 0, and `waitMs` ends when the picture has been fetched. Compare
only frame times, frames and refreshes between on and off.

## To check on a Quest

- The same scene with it on and off, the same evening: frame times, hands, and quick head movements.
- Menus, doors and leaving VR while it's on.
- The debug log should have no `BitBrowser overlap: picture … came as number …`.
