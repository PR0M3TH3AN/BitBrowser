# Updating BitBrowser from inside BitBrowser: a design note (2026-12-09)

Not built. It waits for two of the owner's decisions: **BitBrowser's own
signing key** and **publishing releases**. The key matters most; see
[The signing key](#the-signing-key) below.

## What the visitor sees

1. Now and then (at launch, at most once a day) BitBrowser checks one fixed
   address for a newer version.
2. If there is one, a notice says so: "A new BitBrowser is ready", with what
   changed. In VR it is one of BitBrowser's own panels, never the page's, and
   never while a world is mid-crossing.
3. The visitor taps **Install**, or **Not now** (asked again next day), or
   **Skip this version**.
4. BitBrowser downloads the new version, checks it (below), and hands it to
   the headset's own installer.
5. The headset asks the visitor to confirm. Android requires that for every
   install by an app; BitBrowser can't and shouldn't skip it.
6. BitBrowser restarts as the new version, with the same tabs, settings and
   site data.

A setting turns the checking off.

**Test builds update themselves another way** (wolvic 0039, the owner's ask of
2026-12-14). A BitBrowser Dev build asks its laptop's drop page
(`/newest.json`, on the private network only) at launch and from Developer
options. If the drop page has a newer build, a BitBrowser panel offers
Install / Not now. The download must match the page's size and sha256 and be
this app signed with the same debug key; the headset's installer asks the
visitor to confirm. There's no signed manifest: the drop page is the
owner's own laptop, and Android's same-signer rule is the trust. Release
builds never ask a drop page.

**What the visitor sees during a dev update** (wolvic 0048, the owner's ask of
2026-12-15, after pressing OK looked like a crash):

1. "Downloading BitBrowser dev-…": a bar, the share and megabytes, and Cancel.
   At the first Install press the headset may ask about notifications; the
   panel says why ("so BitBrowser can tell you when it's ready to open").
2. "Checking the file…": size, sha256 and the signer.
3. "Ready to install": BitBrowser will close for a few seconds and reopen by
   itself. Cancel / Install. Then the headset's own confirm.
4. The headset replaces the app, which closes it. The new version opens
   BitBrowser again: from MY_PACKAGE_REPLACED, or the installer's success
   status, whichever the headset lets start an activity from the background.
   A notification, "BitBrowser is updated. Press to open it.", is the
   fallback either way. This only follows an Install press made here in the
   last 30 minutes, never an install from elsewhere.
5. The new version says "BitBrowser is updated" for a few seconds, once.

**Which build is newer** (wolvic 0049): a different file whose own build
time is later than this build's. Each build carries its build time, in
BuildConfig and in `assets/bitbrowser-build.json` inside the APK. The drop
page reads that file and gives it in /newest.json as `built_ms`; the site's
dev.json should give it the same way (`unzip -p <apk>
assets/bitbrowser-build.json`). Before 0049 the rule was "built after this
was installed", so reinstalling an older build hid every newer one.

The debug log names the path that reopened it (`reopen (package-replaced)`,
`reopen (installer-status)`, or `opened by notification`) and how long after
Install, so one real update shows what the Quest allows.

**Testers' dev builds update themselves from the site** (wolvic 0040, the
owner's ask of 2026-12-15). A dev build made without a laptop (the testers'
builds on GitHub Releases, built with `-PbitbrowserNoLog`) asks
`https://browser.bitblocks.network/updates/dev.json` at launch, at most once a
day, and from Settings › Privacy › "Check for updates now". The answer has the
same shape as the drop page's, plus a one-line `notes`:

```json
{"version": 1, "name": "bitbrowser-dev-2026-12-15.apk",
 "url": "https://github.com/PR0M3TH3AN/BitBrowser/releases/download/dev-2026-12-15/bitbrowser-dev-2026-12-15.apk",
 "size": 177669741, "sha256": "29d5c1a1…", "built": "2026-12-15T09:00:00-05:00",
 "notes": "One line of what changed."}
```

- `url` must be one of this repository's release assets; anything else is
  refused. GitHub's https redirect to its file host is followed.
- Newer means a different sha256 and a `built` later than this install. The
  panel says "BitBrowser has an update" with the notes: Install / Not now, and
  Not now is quiet for a day. Then the same checks as above, and the headset's
  installer.
- Settings › Privacy › "Check for updates" turns it off; it's on by default.
  The check is one request to browser.bitblocks.network and sends nothing
  else, the same as the Privacy section below says.
- `dev.json` is published with each dev release. A dev build only ever accepts
  builds signed with the same test key.
- Release builds use neither source. They'll check the signed manifest above;
  the code has one place for it (`BitBrowserDevUpdate.sourceFor`).

## Where it checks

BitBrowser's GitHub Releases, through one fixed address built into the app
(not one a page can change). Each release has:

- the APK;
- a small manifest: version number, the APK's SHA-256, its size, the release
  notes, and the lowest Android/Horizon OS version it runs on;
- a signature over the manifest from a separate **release-signing key** (an
  `ssh-keygen -Y sign` or minisign key, not the APK key).

BitBrowser holds the release key's public half. It installs nothing unless
the manifest's signature checks out and the download matches the manifest's
SHA-256 and size. So a hijacked GitHub account or a swapped file is refused
before the visitor is asked anything.

## What stops a bad update

Three locks, each independent:

1. **The manifest signature** (above): only someone holding the release key
   can say "this is the next BitBrowser".
2. **The download's fingerprint** matches the signed manifest.
3. **Android's own rule:** an update installs over BitBrowser only if it's
   signed with the same APK signing key. Even if 1 and 2 were fooled, a build
   signed by anyone else is refused by the headset itself.

Lock 3 is only as good as the signing key.

## The signing key

**This is the most important decision before BitBrowser goes to anyone.**
Every BitBrowser ever installed is tied to the key it was signed with, for
good:

- **Lose it and no one can be updated, ever.** Android won't install an
  update signed with a different key. Every user would have to uninstall
  BitBrowser and install a new one, and uninstalling deletes everything the
  app holds: tabs, settings, site sign-ins, storage-access grants, and saved
  permissions. There is no recovery and no support desk to ask: Android has
  no "forgot my key".
- **Leak it and someone else can be BitBrowser.** Whoever holds it can make
  an "update" that installs over BitBrowser with no warning beyond the usual
  install prompt, and takes over everything it holds, including the visitor's
  signed-in sessions on every site. For a browser that is the worst case
  there is.
- **It can't be changed after release** without the old key. APK Signature
  Scheme v3 allows moving to a new key, but only by signing the move with the
  old one. A lost key can't be rotated away.

What that means in practice:

- Made once, on a machine that is offline at the time, never on the build
  machine's ordinary disk, and **never** in any repository (the same rule as
  Meta's SDK).
- Kept encrypted with a strong passphrase, in **at least two places** that
  can't fail together (for example a hardware token or an encrypted USB drive
  at home and another kept elsewhere), and the passphrase written down
  separately from both.
- Used only to sign a release, then put away. Test builds keep the debug key.
- The release-signing key (the manifest one) is kept the same way but apart
  from the APK key, so losing one doesn't lose both.
- Worth considering: a v3 rotation to a second key made at the same time and
  kept in a third place, so a single future loss is survivable.

**Made, 2026-12-11. The owner holds it.**

- A PKCS12 keystore, alias `bitbrowser`, RSA 4096, made in memory only, never
  written to disk or put in a repository.
- The owner keeps it and its backups himself. Where it's kept is never written
  down anywhere.
- Its public certificate's SHA-256 fingerprint is
  `47:7C:4E:16:A8:C9:3E:A1:5B:9B:D6:FE:0E:5C:74:B3:DA:D3:FB:CD:AE:AD:9D:E5:EA:10:27:CE:84:11:A5:FF`.
  A release BitBrowser must show this signer; `apksigner verify
  --print-certs` prints it, without colons.
- Signing a release with it is the owner's own step, each time, never an
  agent's.
- Test builds keep the debug key. They must not ship to anyone.

### The release-signing key (the manifest)

**Made, 2026-12-14. The owner holds it.**

- An ed25519 key, made in memory only, with its own passphrase. It's backed up
  apart from the APK key's copies.
- Its public half is what BitBrowser will carry to check a manifest:

  ```
  ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIAPzvc8WDmM0HQ8m5lvhP+xFrTO5KsxOgpsMNNCtKPX5 BitBrowser release notes
  ```

  Fingerprint `SHA256:lsGnVXWiS5spLwLn87rkkP+EiwhalQLtHTUBPmPxUHo`.
- Signatures use `ssh-keygen -Y sign` with the namespace
  **`bitbrowser-release`**. A manifest's signature is checked with
  `ssh-keygen -Y verify -n bitbrowser-release` against the public key above.
- Signing a manifest is the owner's step each time, never an agent's. Where
  the key is kept is never written down.
- The in-app check that uses it waits for the update feature itself, which
  needs the owner's word on publishing releases.

## Privacy

The check tells GitHub that some BitBrowser is asking, from the visitor's IP
address, about once a day. It sends nothing else: no ID, no list of sites, no
version beyond what the address itself implies. The setting to turn it off is
in Settings, Privacy.

## Stores

If BitBrowser is ever in Meta's Horizon Store (on hold), the store updates it
and store rules don't allow an app to update itself. A store build turns this
off. This is for sideloaded BitBrowser. The debug-key test builds have their own
updater, from the drop page (above).

## Building it

- Android's `PackageInstaller` session API, with the
  `REQUEST_INSTALL_PACKAGES` permission. The visitor allows "install unknown
  apps" for BitBrowser once, in the headset's settings.
- Download into the app's own storage, verify, then stream into the session.
  Delete after.
- The VR notice is a panel like the Menu's "Where to?".
- Rough size: a week, after the key and the release process exist.

## Before it can be built

1. ~~The owner decides where the signing key lives and makes it.~~ Made
   2026-12-11; the owner holds it ([TODO](TODO.md), section 10).
2. ~~The release-signing key, the same way.~~ Made 2026-12-14; the owner
   holds it.
3. A written release process: build, sign, manifest, sign the manifest,
   publish, each step the owner's yes.
