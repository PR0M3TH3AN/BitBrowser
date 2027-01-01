# Reproduce the Chromium 158 port

This generates the same experimental patch as the desktop handoff without
putting the Chromium or Wolvic trees in this repository. It does not fetch
anything, change the source checkouts or build an APK. It needs Git, Python 3
and these source files, which can come from sparse checkouts.

| Input | Revision |
| --- | --- |
| OLD | Unmodified Chromium 6a5f91ee13afaeb5cf6fbdca93d1d482ba09d37b |
| BROWSER | Wolvic Chromium 2b07fb42803a2a0e3d0ef9c42d149af2bf882acb with this branch's patches/chromium series through 0071, before any optional trials |
| NEXT | Unmodified Chromium 03768130ff041b65ae5b9ec12e4f1902756ffb44 |
| ANGLE | 5325970247c108762b103c803fda46d81ce23c67 |

In files.txt, the second column is relative to each source root. A leading
equals sign means a path from all three inputs. A plus means BROWSER only.
An x preserves executable mode. The script merges each file onto NEXT, keeps
upstream changes where the merge conflicts, then applies api.patch for the
explicit resolutions. It verifies both sparse tree digests and the generated
patch by replaying it in another temporary directory. A mismatch aborts
before writing the output file. Run from the BitBrowser repository root.

```sh
python3 tests/xr72/m158/port.py "$OLD" "$BROWSER" "$NEXT" "$OUT/m158.patch"
git -C "$NEXT" apply --check "$OUT/m158.patch"
git -C "$ANGLE" apply --check "$PWD/tests/xr72/m158/angle.patch"
```

Use absolute paths and a fresh output filename. In a disposable build tree
apply the generated patch once to Chromium 158 and angle.patch once to its
ANGLE checkout. These replace the Chromium 150 and ANGLE patch series for
this experiment. Keep the shell patches. Run the following host checks
against the resulting trees before building.

```sh
sh tests/foveation/test.sh "$ANGLE" "$NEXT"
WVRROOT="$NEXT" sh tests/xr72/check.sh
```

The offline replay yielded a byte-identical desktop candidate with SHA-256
`ad6c490263eba308ff70205d578a07f6ea4498e557056883a9d8b2355a22687a`.
The early fence experiment remains separate. Full Chromium 158 compilation,
WebXR entry and exit, device foveation and sustained frame times still need
verification.
