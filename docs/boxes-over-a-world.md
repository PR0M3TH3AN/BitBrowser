# Attaching and dictating over a world

Wolvic 0146, 2026-12-22. Not tried on a Quest.

The owner saw the view go black and come back about a second later when turning the head, with the attachment box or
the keyboard's dictation open.

**Read in the code, not seen on a device:** both boxes start heavy work, which can hold a running world up. A world
that is late has its last picture shown again where it was drawn for (wolvic 0136), so a turned head looks past its
edge into black. The panel is drawn into the same picture, so it stands still as well. In the flat room there is no
such picture, and this can't be the cause there.

## What is shown beside a held picture

While one of our panels is open over a world, a second picture lies behind the world's own: the same one, 128 by 128
for each eye, six times as wide and high, its edges drawn out (`Surround.h`). It is there for every picture, not only
once one is late: the headset goes on showing the last frame it was given, and that has to have it already. A turn of
more than about 70 degrees within one hold would still reach black.

It isn't drawn with no panel open, or in a session where the room shows through, and its memory is freed a few
pictures after the panel closes. What it costs hasn't been measured.

The other way was to let the held picture go along with the head, as it did before 0136. Then everything moves with
every turn until the world comes back.

## Heavy work gives way

Reading the speech model, listing the files and making the small pictures run at low priority, one small picture at a
time. A video that Android has no length for is opened only after the list is there.

## Notes to read

Menu, Settings, About & help, Last crash has a line for each of the latest boxes: the build, how long the box was open
and each heavy part took, how long the menus and the picture stood still, how often a frame had nothing in it, and how
often and how long the world was held. No file names and no words. On the headset only: it isn't in any report.

`sh tests/box/test.sh <patched wolvic>` checks the counting and that the two pictures meet at their edges.

## To check on a Quest

- Over a world: attach a picture, then dictate, and turn the head the moment the box opens.
- The line in Last crash afterwards, and whether the world runs worse with a panel open than before.
