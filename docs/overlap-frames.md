# Overlapped frames

Chromium 0049 and wolvic 0135, 2026-12-22. Off by default. Not tried on a Quest.

**Overlap frames in VR worlds**, in Developer Options, read as each VR session starts. Under it: "Heavy worlds may run
smoother. Hands and controllers may follow a little later."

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
- The page's next position is asked for when it hands in a frame, not when it starts one: asked for earlier, it would
  only age while the page works, and hands would trail more. The shell answers in the middle of a round if it must, so
  the page doesn't wait for a whole one.
- No position is given while the headset says not to draw.
- The usual way comes back while a menu, a question or a loading door covers the world.

## With it off

Each frame goes the way it did. `sh tests/overlap/test.sh <patched chromium/src> <patched wolvic>` compares three
records made before the change, line for line:

- what the engine says to the shell (`today.txt`);
- what the shell says to the engine (`shell-today.txt`);
- what the shell's own OpenXR files ask of a headset (`headset-today.txt`): every wait, begin, position, sync, picture
  and end, with their arguments. A stand-in headset goes through entering and leaving a world, frames the page skips,
  hands with no position a refresh ahead, focus lost and back, the headset taken off, being told not to draw, and a
  page that stops answering.

The frame loop itself (`BrowserWorld`) is run by no test: they call its parts in its order.

With it on, the same test runs 10,000 random orders of events, six deliberate faults, and 300 visits with real
threads under a thread checker.

The stand-in headset also goes through 300 random visits with it on: no frame is begun twice, ended twice or left open,
and each picture is shown with its own position.

**A late page** (wolvic 0136). With it off, a world that takes more than 250 ms over a frame makes the shell go a round
without it, and the last picture is shown again. It keeps the position it was drawn for, so the held world stays put as
the head turns. Before, each such round gave it a newer position, and it jumped along with the head. The first picture
after the wait has the position it was drawn for too, and so have the badge and notices over it. In
`tests/overlap/headset-today.txt` only the place of such pictures changed.

**Recentring over a held picture** (wolvic 0137), with it on or off. When the wearer holds the Meta button, the headset's
software moves the origin at a moment it names, and a position read before then means another spot after it. A picture
held across that moment would stand turned away until the page's next one: as long as the stall. It goes with the head
instead until a picture from its own side comes. If tracking is lost just then, the last valid place stays, as it does
for every position while tracking is lost. Each position
says which origin it was read in, so several recentres within one stall are told apart (wolvic 0138). Before the headset
has given any position, a frame looks straight ahead. The stand-in headset recentres some 1,200 times to check it, a
third of them soon after another, and loses tracking in between and before the first position.

## How old the positions get

`AgeTest.cpp` plays both halves' rules on a clock. The costs are guesses, so only the differences count. With 12 ms for
the page and 12 for the drawing, then 25 and 25:

| the next position is asked for | lies unused | age when shown | a frame takes |
| --- | --- | --- | --- |
| today's way, not overlapped | | 56 and 83 ms | 27.8 and 55.6 ms |
| when the page starts a frame | 11.9 and 25.8 ms | 67 and 109 ms | 13.9 and 27.8 ms |
| when it hands one in | 0 and 0 ms | 54 and 81 ms | 15.0 and 28.5 ms |
| the same, and answered mid-round (built) | 0 and 0 ms | 56 and 83 ms | 13.9 and 27.8 ms |

So on this clock two equal loads cost no age, and uneven ones up to a refresh: with 12 and 25 ms, 69 ms today and 83
overlapped. A light world that already keeps up (4 and 8 ms) gains nothing and pays a refresh, 42 and 56 ms. The clock
leaves out what the two sides cost each other when they run at once.

## Speed tests

`frameParts` ([headset-load.md](headset-load.md)) means something else with it on: one frame's parts still follow each
other, but the next frame's `pageMs` runs during them, so together they can be more than `frameMs`. `pageMs` leaves
out the wait for the last copy, `askMs` is close to 0, and `waitMs` ends when the picture has been fetched. `copyMs`
also holds the wait for the shell to fetch the picture before, so a long one doesn't show by itself that a buffer was short. The
page's wait for its next position is in none of the parts, only in `frameMs`. Compare
only frame times, frames and refreshes between on and off.

## One evening, off then on

Both runs on the same build. It must have the hands fix (wolvic 0134) too, or a change in the hands can't be told
from this.

1. Charge the headset, and let it cool. Note the charge.
2. Menu › Settings › Developer Options: **Overlap frames in VR worlds** off, **Faster drawing in VR worlds** on.
3. Start VR in the Forge, run its speed test from the place it starts at, and press Send.
4. Go to the fires, where the delay is largest, and stay a minute: turn your head quickly, wave both hands, grab something.
5. Leave VR, switch **Overlap frames in VR worlds** on, and charge back to about the same.
6. Start VR again. The same test from the same place, Send, and the same minute by the fires.
7. Off once more, if there is time: a third run shows how much two equal runs differ.

Compare on and off only within one build. A report from this build isn't to be compared with one from 2026-12-22-hands
or older for smoothness in stalls or skipped frames: with overlap off too, a picture shown again now keeps its place.

What decides it: frame times, frames and refreshes from the reports, the average of `positionAgeMs` on against off, and by eye whether hands and controllers follow
late, or anything shakes or jumps. Don't go by the open menu on the forearm: it eases after the arm on purpose. If later hands bother you, it stays off, whatever the figures say.

BitBrowser says with each test whether the switch was on and how old the positions were (`overlapFrames` and
`positionAgeMs`, [headset-load.md](headset-load.md)). Until the page and BitPulse take those fields, note which run was
which.

## To check on a Quest

- Hold the Meta button to recentre while a world loads or stalls: the held picture stays in front of you.
- The same scene with it on and off, the same evening: frame times, hands, and quick head movements.
- Menus, doors and leaving VR while it's on.
- Every ten seconds the debug log says how old the positions were when their pictures were shown: `BitBrowser overlap:
  positions were … ms old when shown, the oldest … (… pictures)`. Hands that lag show here, late frames in `frameMs`.
  It is `positionAgeMs`'s measure, so compare it with that of the run with the switch off.
- Likewise `BitBrowser overlap: the page waited … ms for its position, the longest … (… frames)`. If overlap turns out no
  faster, this says whether that is why.
- That pictures come with their own mark (`eglPresentationTime`, read back with `getTimestamp`). Without one, the number
  the engine gave is used.
- The debug log should have no `BitBrowser overlap: picture … came as number …`.

## Next, if a Quest shows the gain is real

Nobody should have to switch it on, and a world that keeps up must not pay a refresh for nothing. So BitBrowser would
decide by itself: overlapped only where a world misses its refresh, with enough slack that it doesn't go back and forth,
and changed only at a moment nobody sees, such as behind a loading door. Nothing of this is built.
