# Why BitBrowser last stopped

Menu › Settings › About & help › Last crash lists the latest stops from Android's own record, on the headset only.
With wolvic 0140 **one report**, for the latest stop, also goes to BitBlocks by itself at the next start. The page shows
every value in it, whether it has gone, and its receipt.

**It is on** since wolvic 0151: BitBlocks takes these reports. With `BitBrowserReports.OPEN` set to `false` there is no
switch and no notice, and nothing is sent.

**A stop as it starts** (wolvic 0152, `StartGuard`): the next start sends its report first, before the engine and the
tabs, if the visitor has seen the notice. A build that stops before the notice has been up for its 20 seconds can't send:
nothing goes before the visitor is told. Last crash on the headset shows it all the same, and after two such stops
BitBrowser opens plainly, so that page can be reached.

Settings › Privacy › **What is shared** (wolvic 0149) says what every report holds, who gets
it and how to turn it off; pressing the first start's notice opens it. Whoever adds a value to a report adds it there and
raises the notice's number. Its sentence on who can read the reports is BitPulse's, word for word; it changes only together
with BitPulse.

## The switch, and being told

- **"Share speed and crash reports"** in Settings › Privacy. On at first in Dev builds, by the owner's decision of
  2026-12-22; what other builds start with is decided later, in one place (`ON_AT_FIRST`). It covers the speed
  reports too ([speed-reports.md](speed-reports.md)).
- **Off** means nothing goes and nothing waits to go. Turned on again, only stops from then on are sent.
- **Told first.** The first start shows what goes, what is never in it, and where the switch is, for 20 seconds outside VR. Reports go from the start after that. When something new is added, `NOTICE` goes up by
  one and everyone is told again before anything goes.
- **When it goes:** 20 seconds after a start, never while a world is in VR, one try each start. No answer, too many
  or closed: the next start tries again. A refusal is final.
- While Do Not Track is on (Settings, Privacy; wolvic 0143)
  nothing goes and nothing waits, whatever the switch says, and the pages say why.

## What is in it

Which part stopped (the app, graphics or a page), why, Android's code
for it and the signal, whether BitBrowser had opened, the day in UTC, BitBrowser's version and build, the headset's model, Android's version, the
memory used to the nearest 10 MiB, up to ten places in code, a random number and the kind of report. A value that
isn't known is sent as `null`.

- **Never in it:** the time of day, the engine's or an exception's message, page addresses or titles, anything typed or
  said, the microphone's steps, names, keys, or a number for the headset or the person.
- **Places** are an allow-list, not a filter: a known library and the place in it, or a class, method and line in
  known code. Anything else is the word `other`.
- **The random number** is new for each stop. Another try sends the same one, so it isn't counted twice. Its first ten characters are the receipt.
- **With the request:** no cookies, no sign-in, no page address, and `BitBrowser` as the only name.
- It is kept for 90 days, and up to 30 more in backups. Cloudflare handles the connection, including the IP address.

## When nothing is sent

- The visitor closed BitBrowser, it was updated, a permission changed, or it ended by itself in the ordinary way.
- Graphics or a page ended within 10 seconds of the app itself, without a crash of its own: the app's end says why.
- The stop is more than 90 days old.

## The build that stopped

Android's record doesn't say which build was running. BitBrowser notes its version and Android's at each start when
they have changed, in a file of its own. A stop from before that note has no build, and then no places either: a place
means nothing without its build.

## Before or after it had opened

Last crash also says whether BitBrowser itself stopped before or after it had opened, and which build it was (wolvic
0144). BitBrowser leaves Android a note of at most 128 bytes at its start (`setProcessStateSummary`), and changes it once
its first window has something to show and three more seconds have passed. Android keeps the last note beside its
record of the stop. A stop of an older build has no note, and the page then says nothing about it.

With wolvic 0145 the report has it too, as `opened`: `true`, `false` or `null`. `false` means BitBrowser stopped before
its first window had been open for 3 seconds. `null` means it isn't known, and it is always `null` for graphics or a page.
BitBlocks takes a report only with this field in it.

Tests: `LastExitTest`, `LastCrashTest`. Android's own records have not been read on a Quest with this yet.
