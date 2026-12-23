# Changing how native code is compiled

## What happened

2026-12-22-hands wouldn't open on the owner's Quest 3S: it crashed at the start. Its replacement,
2026-12-22-handsback, opened. The two builds have the same source except for wolvic 0133, which compiled the headset
shell at `-O2` instead of `-O0`. It was meant for the KTX picture libraries too, but they set `-O0` themselves: their
code is the same, byte for byte, in both builds.

That makes `-O2` very probably the trigger. It isn't proven: each build was reported once, and the failing line isn't
known yet. `-O2` can also bring out a mistake in our code that was there all along. 0133 is out of the patch set until
the cause is found and mended.

## Why no check of ours saw it

- Nothing here runs the headset's native code. The unit tests run Java. The native tests compile a few small pieces for
  the computer they run on. The checks on an APK look at what is in it, not at whether it starts.
- All 248 unit tests of that build passed, and so did a compile of all 91 shell files. After the crash, the compiler's warnings (missing
  returns, unset values, bad casts) and its analyser over the same files still found nothing that explains it.
- The build also held a VR button, headset figures, hand tracking and a new engine. So the crash pointed at five things
  instead of one. [TODO.md](TODO.md) already said that `-O2` had to come back as a build of its own.

## The rule

A change to how native code is compiled (optimisation, asserts, the NDK, the C++ library, linking):

1. goes on the update feed alone, in a build with nothing else new in it;
2. has its way back built first, from the same head without the change, with a higher version code, because Android
   won't install an older build over a newer one;
3. is called good only after it has started on a Quest.

## Bringing `-O2` back

1. Read the crash record of 2026-12-22-hands (Menu, Settings, About & help, Last crash): the signal, the thread and the
   first places in `libnative-lib.so`.
2. Find that line with the symbols of the same build, and mend it. The mend goes out first, at `-O0`.
3. Then `-O2`, by the rule above.
