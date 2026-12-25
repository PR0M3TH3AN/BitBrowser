# Before a build is offered

Two builds in two days crashed at startup on the owner's Quest, 2026-12-22-hands and 2026-12-23-reports. Both had passed
every test. The tests run pieces of the app on a computer; none of them starts the whole app, and none runs the headset's
native code. So a passed test says little about whether a build starts. These rules follow from that (the owner asked for
them on 23 December 2026).

## The rules

1. **Tests and starts are two things.** [releases.md](releases.md) has a line for each build: whether its tests passed,
   and who started it, where and how often. A build is confirmed after two starts on a headset.
2. **The way back comes first.** It is built from the last confirmed build with a higher version code, because Android
   won't install an older build over a newer one. It is checked and waiting before the build is offered. **The two are
   ordered together, the way back second, and both numbers are above every build on the page.** On 24 December inroom had to
   be built again: its number was below the way back's before it, so nobody who had gone back could have installed it.
3. **One group of changes in a build.** Engine and app changes go in separate builds. If an engine change needs its app
   half, those two go together, with nothing else ([below](#which-engine-changes-need-their-app-half)). A change to how native code is compiled goes alone
   ([native-compile-settings.md](native-compile-settings.md)).
4. **Every offer says in its first two sentences whether the build has ever been started.** No build has, before the owner
   starts it: nothing here can start one ([below](#what-the-emulator-can-and-cant-do)). The notes may say "installs over the
   last one" where that was tried, never "starts".
5. **After two early stops BitBrowser opens without last time's tabs, Room layout or measuring** (wolvic 0152, in every
   build from the first that has it). It doesn't help if the app stops before its own code runs.
6. **The download page offers a build whose code is known to open,** beside the newest if they differ.
   "First time" on the test page offers the newest build that has been seen starting on a headset; the newest one to be
   tried stands under "I have it already" and in Updates.
7. **A build that keeps something new on the headset adds it to `OldDataTest`,** as it writes it.

## The steps

1. The desktop runs the whole check at the exact commit. The result goes into the table.
2. The way back is built and checked, and gets its line.
3. While the emulator is set up on the desktop: the new build is installed over the one on the page, and the way back over
   the new one. For builds from wolvic 0152 on, the start mark is there after a start.
4. `python3 tools/release-check.py offer <build> --way-back <build> --first-try --since <commit of the build before>`
5. The build is offered to be tried. After two starts that stay up, its line says so, and "First time" on the test page
   moves to it in the same pull request (the script asks for it).
6. The same command without `--first-try`. Only now does it count as the build to go back to.
7. If it doesn't open: the way back goes out at once, and the line says `crashed`.

Without arguments the script checks the table, that the site doesn't offer a build that is known to crash, that "First time"
offers the newest build seen starting, and that the page is the one made from `site/index.html.in`.

## Which engine changes need their app half

The two share a piece of memory, laid out in `moz_external_vr.h`. Each has a copy of that file. A field added on one side
only shifts everything behind it, and until chromium 0055 nothing noticed. So a change to that file always goes into both
at once, and three things watch over it (chromium 0055, wolvic 0154):

1. **While compiling:** each copy holds the size. Another field, and it doesn't compile until the numbers are raised.
2. **Before a build:** `python3 tools/release-check.py memory <wolvic> <chromium>` compares the two copies, and a unit test,
   `SharedMemoryTest`, compares the app's with the engine file it is built with. `tests/overlap` tries the engine's comparing.
3. **On the headset:** the engine compares version and size as VR is set up. Where they differ, pages are told that there
   is no VR, nothing is read, and Last crash says why.

| Engine change | Needs in the app | Why |
|---|---|---|
| chromium 0052, when the headset side wakes | wolvic 0139, in the same build | Four fields more in the shared memory |
| chromium 0053, timing a world | nothing | New calls that nobody has to use. wolvic 0142 uses them and can't go first |
| chromium 0054, Do Not Track | nothing | A new call, off unless used. wolvic 0143 uses it and can't go first |
| chromium 0055, the comparing | wolvic 0154, in the same build | The version number goes up in both |

## What the tests now cover

`OldDataTest` reads the files and notes that handsback, noblack, room, reports and builds with the plain start leave on a headset: as those builds
write them, and empty, cut off, filled with zeros or other bytes, or with a folder in their place. The contents are made
by hand from each build's code, not copied from a headset. `WindowsStateStoreTest` covers the tab file. Writing them
brought up one fault: a tab file that reads well but lacks parts would stop every start (mended in wolvic 0153). No build
is known to have written one, so this is not taken for the cause of the December crash.

**Not covered:** the whole app starting, its windows, the engine, native code, Android's database upgrades.

## What the emulator can and can't do

Tried on 24 December 2026 with Google's Android 11 image on the desktop: safeback, handy, inroom and outofroom, eight starts.

- **It can't start BitBrowser.** Every build stopped within 9 ms of loading the engine, also safeback, which opens on a
  Quest. Our builds are for ARM; the image translates them for the PC and doesn't know one instruction the engine uses
  (`pmull`). So a stop there says nothing about a headset.
- **It wouldn't get much further.** The app asks for the headset's own software, an OpenXR runtime, as it starts, and the
  emulator has none.
- **It can show** that one build installs over another, and that the start mark is written before the engine loads.

An engine built only for the emulator would test another file than the one people install, so there is none.

## Still to come

**A start check on the desktop** comes with the Linux build ([plans/every-platform.md](plans/every-platform.md)), which can run there
as it is. It will cover what the platforms share, not the Android half.

**BitBrowser Preview,** a second app beside the everyday one, with its own data and feed. New builds go there first.

| Part | What it takes |
|---|---|
| Package | A suffix, `network.bitblocks.bitbrowser.preview`, by a build switch. The home page's address holds the package name and must follow it |
| Name and icon | "BitBrowser Preview" and an icon of its own |
| Native code | Nothing found that holds the package name. To be confirmed by a start |
| Signing | The same Dev key |
| Updates | An address of its own on the site; it never offers the everyday app's file, nor the other way round |
| Links | It doesn't offer itself for web links, so Android never asks which of the two to use. Its own update page still opens in it |
| The visitor | Signs in once more there, and sets it up once. About 180 MB, and its own site data |
| Each release | Two APKs from the same commit, both checked |

Only builds meant for the everyday app go there. Moving one on to the everyday app is done by hand, after the owner says it
opened.

What Preview can't show: it has other data than the everyday app, so a crash that needs the everyday app's tabs or
settings can still happen there. Rule 5 and the way back stay needed.
