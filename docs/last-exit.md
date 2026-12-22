# Why BitBrowser last stopped

Menu › Settings › About & help › Last crash lists the latest stops from Android's own record, on the headset only.
With wolvic 0140 the same page can also send **one report**, for the latest stop, and only when the visitor presses
**Send to BitBlocks**. Never by itself, at a start or in the background.

**It is off.** `LastExit.OPEN` is `false` until BitBlocks takes these reports; the page then shows no report and no Send.

## What is in it

The page shows every value before anything goes: which part stopped (the app, graphics or a page), why, Android's code
for it and the signal, the day in UTC, BitBrowser's version and build, the headset's model, Android's version, the
memory used to the nearest 10 MiB, up to ten places in code, a random number and the kind of report. A value that
isn't known is sent as `null`.

- **Never in it:** the time of day, the engine's or an exception's message, page addresses or titles, anything typed or
  said, the microphone's steps, names, keys, or a number for the headset or the person.
- **Places** are an allow-list, not a filter: a known library and the place in it, or a class, method and line in
  known code. Anything else is the word `other`.
- **The random number** is new for each stop. Pressing Send again after no answer sends the same one, so it isn't
  counted twice. Its first ten characters are the receipt.
- **With the request:** no cookies, no sign-in, no page address, and `BitBrowser` as the only name.
- It is kept for 90 days, and up to 30 more in backups. Cloudflare handles the connection, including the IP address.

## When there is no Send

- The visitor closed BitBrowser, it was updated, a permission changed, or it ended by itself in the ordinary way.
- Graphics or a page ended within 10 seconds of the app itself, without a crash of its own: the app's end says why.
- The stop is more than 90 days old.

## The build that stopped

Android's record doesn't say which build was running. BitBrowser notes its version and Android's at each start when
they have changed, in a file of its own. A stop from before that note has no build, and then no places either: a place
means nothing without its build.

Tests: `LastExitTest`, `LastCrashTest`. Android's own records have not been read on a Quest with this yet.
