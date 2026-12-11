# The build, as set up on the owner's laptop

Copies of the hand-written parts of `~/bitbrowser-build`, kept here so that a
lost drive costs a download, not the work (NSWP fleet rule 15). The build tree
itself is generated and is not kept.

| File | What it is | Where it goes |
|---|---|---|
| `RECIPE.md` | From an empty machine to the Quest APK served on the LAN, step by step | read it, don't copy it |
| `RESUME.md` | The running notes: how far the build got, how to resume, what went wrong | `~/bitbrowser-build/RESUME.md` |
| `args.gn` | The engine's build arguments, including the three Wolvic needs that its `CHROMIUM.md` leaves out | `chromium/src/out/Default/args.gn` |
| `heavy-build.sh` | Runs a build under the machine's one heavy-run lock, at low priority | `~/bitbrowser-build/heavy-build.sh` |
| `local.properties.example` | Points Wolvic's Gradle build at the Android SDK and the engine libraries | `wolvic/local.properties` |

Not kept, on purpose: Meta's Platform SDK (its licence forbids putting it in
an open-source tree; download it from Meta), the Android SDK, the engine and
Wolvic checkouts, and the built APKs.
