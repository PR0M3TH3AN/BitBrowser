# Builds, and whether they start

One line for each build that was on the update feed or waits as a way back, newest first. "Tests" says the desktop's
checks passed. "Quest starts" counts starts on a headset that somebody saw and told us of. They are two things:
2026-12-23-reports passed every test and crashed at startup. The rules are in [release-safety.md](release-safety.md), and
`python3 tools/release-check.py` reads this table.

- **Quest starts:** a number, `some` (it opened, nobody counted) or `0` (nobody told us).
- **State:** `confirmed` (at least two starts seen, or the owner said it works), `untried`, `crashed`.
- **Code of:** the build whose code it is, for a build made again with a higher number. Otherwise `own`.

| Build | Version code | Code of | Tests | Quest starts | State | Who, when, what |
|---|---|---|---|---|---|---|
| 2026-12-30-back | 203641906 | 2026-12-30-edges | pass | 0 | untried | The way back from speed, nospeed and sharp: the code and engine of edges again with a higher number. This file itself hasn't been started |
| 2026-12-30-nospeed | 203641853 | own | pass | 0 | untried | speed with softer edges, overlapped frames and Vulkan off and their rows gone. Same new engine, so no help if that doesn't start |
| 2026-12-30-speed | 203641847 | own | pass | 0 | untried | sharp on a new build of the engine: softer edges say why the driver didn't take them, Vulkan for one start, more figures for our own speed tests |
| 2026-12-30-nosharp | 203641638 | 2026-12-30-edges | pass | 0 | untried | The way back from sharp: the code and engine of edges again with a higher number. This file itself hasn't been started |
| 2026-12-30-sharp | 203641633 | own | pass | 0 | untried | On the feed on 30 December, then replaced by speed, which has all of it: edges, plus the menu and its panels as sharp as a page in the room while there is room, reports one after another, and VR begins without waiting for the app |
| 2026-12-30-noedges | 203640722 | 2026-12-30-namec | pass | 0 | untried | The way back from edges: the code and engine of namec again with a higher number. This file itself hasn't been started |
| 2026-12-30-edges | 203640715 | own | pass | 2 | confirmed | A Quest 3S, 30 December: two starts seen in its own reports, no stop. Softer edges on Strong: "i could not tell the difference"; most likely they never came on. On the feed since 30 December: namec, plus softer edges in worlds (off at first) on an engine of its own, and a bar that isn't drawn can't be pressed. App 65765326, engine ae6a40d3 |
| 2026-12-30-nonamec | 203640041 | 2026-12-29-smallb | pass | 0 | untried | The way back from namec: the code of smallb again with a higher number. This file itself hasn't been started |
| 2026-12-30-namec | 203640036 | own | pass | 0 | untried | smallb, plus the headset's name for websites, "Desktop site" at once, windows in one fixed order, the pointer's dot on our own panels, and a place for the hands before any window |
| 2026-12-30-noreportsb | 203640003 | 2026-12-28-files | pass | 0 | untried | The second way back from smallb: the code of files again with a higher number, without reports. The older noreports can't be installed over smallb. This file itself hasn't been started |
| 2026-12-29-nosmallb | 203632356 | 2026-12-29-reports | pass | 0 | untried | The way back from smallb: the code of reports again with a higher number. This file itself hasn't been started |
| 2026-12-29-smallb | 203632350 | own | pass | 2 | confirmed | A Quest 3S, 30 December: two starts seen in its own reports. The owner said "It opened twice", without naming the build; whether the list holds was not said yet. On the feed since 30 December: reports, plus a file list that stays where it was scrolled to, more counts in the line about a box, Go back past the look-up of a Nostr address, five faults kept in Last crash, a no for a page whose window has gone, and the note on reports counted after 8 seconds |
| 2026-12-29-noreports | 203631234 | 2026-12-28-files | pass | 0 | untried | The way back from reports: the code of files again with a higher number, without reports. This file itself hasn't been started |
| 2026-12-29-reports | 203631228 | own | pass | 0 | untried | files, plus reports on why it last stopped and how long pages take to load |
| 2026-12-28-nofiles | 203630014 | 2026-12-28-mend | pass | 0 | untried | The way back from files: mend's code again with a higher number. This file itself hasn't been started |
| 2026-12-28-files | 203630008 | own | pass | some | confirmed | The owner, Quest 3S, 29 December: it opens, and it ran a whole speed test. On the feed since 29 December: mend, plus Files in the menu, tabs closed at the end and two open at the start, wide windows over a world, the stars between worlds, and mends for the file picker and for calls to the headset that fail |
| 2026-12-28-nomend | 203621931 | 2026-12-24-inroom | pass | 0 | untried | The way back from mend: inroom's code again with a higher number, so it can still stop when a page asks for a permission. This file itself hasn't been started |
| 2026-12-28-mend | 203621925 | own | pass | 2 | confirmed | The owner, Quest 3S, 28 December: "yes bitbrowser opened fine twice in a row". On the feed since 28 December: inroom with one mend, for the stop below |
| 2026-12-24-outofroom | 203580441 | 2026-12-23-safeback | pass | 0 | untried | The way back from inroom: safeback's code again with a higher number. It opened as safeback; this file itself hasn't been started |
| 2026-12-24-inroom | 203580435 | own | pass | some | confirmed | The owner, Quest 3S, 28 December: it opens, and it stopped twice in use, at 18:48 and 19:04. The second time an answer to a page's permission question ended the app; mended in 2026-12-28-mend. On the feed since 24 December: handy with Room layout, off until Fit room is pressed |
| 2026-12-24-safeagain | 203580203 | 2026-12-23-safeback | pass | 0 | untried | The way back from handy: safeback's code again with a higher number. It opened as safeback; this file itself hasn't been started |
| 2026-12-23-plainagain | 203571843 | 2026-12-23-safeplain | pass | 0 | untried | safeplain's code again with a higher number, meant as the way back from handy, but on GitHub only: safeplain isn't known to open. This file itself hasn't been started |
| 2026-12-23-handy | 203571805 | own | pass | 2 | confirmed | The owner, Quest 3S, 24 December: "opened. closed and opened again. and it seems to work." On the feed since 24 December: safeplain with BitAgents kept as it was left and one press away, and the room window only for a scan or a code |
| 2026-12-23-plainback | 203571518 | 2026-12-22-handsback | pass | 0 | untried | The way back from safeplain: on the download page since 23 December, not on the feed. Its code opened as handsback; this file itself hasn't been started |
| 2026-12-23-safeplain | 203571503 | own | pass | 0 | untried | On the feed since 23 December: safeback with a safer start |
| 2026-12-23-openback | 203571401 | 2026-12-22-handsback | pass | 0 | untried | On the download page on 23 December, until plainback took its place. Its code opened as handsback; this file itself hasn't been started |
| 2026-12-23-safeback | 203571208 | 2026-12-22-noblack | pass | some | confirmed | The owner, Quest 3S, 23 December: "The main APK download worked on the Quest." On the feed that day, as the way back from reports |
| 2026-12-23-reportsback | 203571149 | own | pass | 0 | untried | Never on the feed: too close to the build that crashed |
| 2026-12-23-reports | 203571143 | own | pass | 0 | crashed | The owner, Quest 3S, 23 December: "crashes on startup". Cause not found yet |
| 2026-12-23-room | 203570531 | own | pass | 0 | untried | |
| 2026-12-23-agents | 203570405 | own | pass | 0 | untried | |
| 2026-12-22-noblack | 203562306 | own | pass | 0 | untried | |
| 2026-12-22-overlap2 | 203561329 | own | pass | 0 | untried | |
| 2026-12-22-handsback | 203560246 | own | pass | some | confirmed | The owner, Quest 3S, 22 December: "yes it works" |
| 2026-12-22-hands | 203560232 | own | pass | 0 | crashed | The owner, Quest 3S, 22 December: "crashes and wont open". See [native-compile-settings.md](native-compile-settings.md) |

Earlier builds aren't listed: nobody noted their starts at the time.
