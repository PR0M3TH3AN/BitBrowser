# Building BitBrowser from nothing, on a new Linux machine

Everything needed to go from an empty home folder to the Quest test APK,
served to the headset over the LAN. It was written for the owner's desktop
(12 cores, 62 GB) on 2026-12-11. It also works anywhere else with enough room
(about 160 GB free).

There's nothing secret in it: no keys, no signer and no payment code. The APK
is signed with the debug key Gradle makes on that machine.

**Steps that need the owner:**
- Step 0: `sudo` for system packages.
- Step 5: accepting the Android SDK licence.
- Step 6: downloading Meta's Platform SDK. Meta's terms forbid putting it in an
  open-source tree, so it's never in this repo.

## 0. System packages (owner, sudo)

On Linux Mint or Ubuntu:

```bash
sudo apt install git python3 curl unzip openjdk-17-jdk rsync
```

Chromium's own dependency script installs the rest, run once after step 2:
`sudo ./build/install-build-deps.sh --android` in `chromium/src`.

## 1. The folder and the heavy-run wrapper

```bash
mkdir -p ~/bitbrowser-build/{aar,apks,logs}
git clone https://github.com/PR0M3TH3AN/BitBrowser ~/Documents/GitHub/BitBrowser
cp ~/Documents/GitHub/BitBrowser/build/heavy-build.sh ~/bitbrowser-build/
git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git ~/bitbrowser-build/depot_tools
export PATH="$HOME/bitbrowser-build/depot_tools:$PATH"
```

`heavy-build.sh` takes the machine's one heavy-run lock and runs at nice 19.
When `bitblocks-capped` is on the PATH, it also runs under a memory cap. If
the machine has no `bitblocks-capped`, put this in `~/.local/bin/bitblocks-capped`:

```sh
#!/bin/sh
exec systemd-run --user --scope --quiet --collect \
  -p MemoryMax="${BITBLOCKS_MEMORY_MAX:-48G}" -p MemorySwapMax="${BITBLOCKS_SWAP_MAX:-2G}" "$@"
```

Then `chmod +x ~/.local/bin/bitblocks-capped`. The desktop is allowed 48G.

## 2. Chromium, at Wolvic's branch (about 100 GB, a few hours)

```bash
mkdir -p ~/bitbrowser-build/chromium && cd ~/bitbrowser-build/chromium
cat > .gclient <<'EOF'
solutions = [
  {
    "name": "src",
    "url": "https://chromium.googlesource.com/chromium/src.git",
    "managed": False,
    "custom_deps": {},
    "custom_vars": {
      "checkout_pgo_profiles": True,
    },
  },
]
target_os = ["android"]
EOF
git clone --no-checkout https://chromium.googlesource.com/chromium/src.git src
cd src
git remote add wolvic-chromium https://github.com/Igalia/wolvic-chromium
git fetch wolvic-chromium wolvic
git switch -c bitbrowser 2b07fb42803a2a0e3d0ef9c42d149af2bf882acb   # Chromium 150.0.7871.93, Wolvic's branch
git -c user.name=BitBrowser -c user.email=PR0M3TH3AN@users.noreply.github.com \
  am ~/Documents/GitHub/BitBrowser/patches/chromium/*.patch
gclient sync -D --nohooks --no-history
# ANGLE is a repository of its own inside Chromium's; its patches go on after the sync
git -C third_party/angle -c user.name=build -c user.email=build@localhost \
  am ~/Documents/GitHub/BitBrowser/patches/angle/*.patch
gclient runhooks
```

All 16 patches should apply cleanly. If one doesn't, stop and say which.

## 3. The engine build

```bash
cd ~/bitbrowser-build/chromium/src
mkdir -p out/Default && cp ~/Documents/GitHub/BitBrowser/build/args.gn out/Default/args.gn
gn gen out/Default
BITBLOCKS_MEMORY_MAX=48G sh ~/bitbrowser-build/heavy-build.sh autoninja -j 10 -C out/Default content_shell_resources_grit content_aar ui_aar
```

`content_shell_resources_grit` is named by itself, as in Wolvic's own `wolvic/REBASE.md`: nothing in the engine's package asks for
it, yet one of its files needs the header it makes. Without it a build in a fresh folder stops near the end.

This is the official ThinLTO build, as `build/args.gn` sets it. From
scratch, expect several hours on 12 cores. The final link of
`libcontent_native.so` needs roughly 10 to 16 GB, which is why a 15 GB laptop
can't do it.

Then package the engine for the app:

```bash
./fix_aar.sh out/Default/Content.aar && ./fix_aar.sh out/Default/ChromiumUi.aar   # the fixed files land in chromium/src
cp Content.aar ChromiumUi.aar ~/bitbrowser-build/aar/
```

## 4. Wolvic, the app

```bash
git clone https://github.com/Igalia/wolvic ~/bitbrowser-build/wolvic
cd ~/bitbrowser-build/wolvic
git switch -c bitbrowser 5e1069df8bb7e13ec029636ef3b3ab763e479ae1
git submodule update --init      # KTX-Software's LFS files aren't needed
git -c user.name=BitBrowser -c user.email=PR0M3TH3AN@users.noreply.github.com \
  am ~/Documents/GitHub/BitBrowser/patches/wolvic/*.patch
mkdir -p app/src/chromium/assets
cp ~/bitbrowser-build/chromium/src/out/Default/snapshot_blob.bin app/src/chromium/assets/snapshot_blob_64.bin
cp ~/bitbrowser-build/chromium/src/out/Default/icudtl.dat ~/bitbrowser-build/chromium/src/out/Default/wolvic.pak app/src/chromium/assets/
```

Repeat the three asset copies in **every new shell checkout** and after
changing the engine. The AARs omit these files. ARM64 Chromium builds
with patch 0105 reject missing or empty inputs before compilation.

## 5. The Android SDK (owner accepts the licence)

Download the command-line tools from developer.android.com into
`~/bitbrowser-build/android-sdk/cmdline-tools/latest`. Then:

```bash
~/bitbrowser-build/android-sdk/cmdline-tools/latest/bin/sdkmanager --sdk_root=$HOME/bitbrowser-build/android-sdk \
  "platforms;android-36" "build-tools;35.0.0" "ndk;27.0.12077973" "cmake;3.22.1" "platform-tools"
```

`sdkmanager` asks to accept the licence: that's the owner's yes.

`wolvic/local.properties`, with the user's own home in place of `/home/user`:

```
sdk.dir=/home/user/bitbrowser-build/android-sdk
chromium_aar=/home/user/bitbrowser-build/aar
```

## 6. Meta's Platform SDK (owner)

Get version 207.0 and unpack it into `wolvic/third_party/OVRPlatformSDK`.
Either the owner downloads it from Meta's developer site, accepting Meta's
terms, or copies it themselves from a machine that already has it
(`~/bitbrowser-build/wolvic/third_party/OVRPlatformSDK` on the ThinkPad).

## 7. The APK

The test build sends its log to the one drop page, which is the ThinkPad's
(`192.168.68.85`, the owner's word, 2026-12-11), wherever the APK is built.

```bash
cd ~/bitbrowser-build/wolvic
JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64 sh ~/bitbrowser-build/heavy-build.sh \
  ./gradlew assembleOculusvrArm64ChromiumGenericDebug -PbitbrowserLogTo=http://192.168.68.85:8898
B=~/bitbrowser-build/apks/bitbrowser-windows-$(date +%F).apk
cp app/build/outputs/apk/oculusvrArm64ChromiumGeneric/debug/Wolvic-oculusvr-arm64-chromium-generic-debug.apk "$B"
sha256sum "$B"
unzip -p "$B" lib/arm64-v8a/libcontent_native.so | strings | grep -c "BitBrowser window: opened by"   # 1 or more: the new engine is in it
```

Test builds compile Wolvic's native code at -O0. wolvic 0133 made it -O2 and was
taken out again: that build crashed at the start on a Quest
([docs/native-compile-settings.md](../docs/native-compile-settings.md)). Two more options:

- `-PbitbrowserNoLog` leaves the test log out: nothing kept or sent, no engine
  logging to stderr. Use it to measure a world as a visitor would run it.
- `-PbitbrowserBuildTag=<tag>` names the build apart in the headset's library
  ("BitBrowser Dev <tag>") and in its version ("<version>-<tag>"), for
  side-by-side trials.
  The tag is the day, then nothing, one or two letters, or a dash and one word of at most 12 lowercase **letters**:
  `2026-12-23`, `2026-12-23b`, `2026-12-23-agents`. No digits in the word: Forge, BitPulse and our own reports don't
  read `-overlap2`, and then a speed test doesn't say which build it ran in.

The drop page lists every test build in `BITBROWSER_APKS` at `/builds`, each
at `/apk/<file name>`. `/apk` stays the newest, or the file named in
`newest.txt` in that folder.

The debug build is signed with `~/.android/debug.keystore`, which Gradle makes
on first use. That's enough to sideload.

Before distribution, check the final APK against the Chromium output that
produced its AARs. Repeat on the signed download. This checks that Android
can open the three assets uncompressed and that all four files match the
engine build. It complements signature and alignment checks.

```bash
python3 ~/Documents/GitHub/BitBrowser/tools/check-quest-apk.py "$B" ~/bitbrowser-build/chromium/src/out/Default
```

## 8. Serve it to the Quest

There's one drop page, on the ThinkPad. It serves the APKs in
`~/bitbrowser-build/apks-desktop` there, so an APK built elsewhere is copied
into that folder. It was started like this; run it the same way on any
machine that takes over:

```bash
cd ~/bitbrowser-build/logs
BITBROWSER_APKS=$HOME/bitbrowser-build/apks-desktop python3 ~/Documents/GitHub/BitBrowser/tools/log-collector.py headset.log 8898
```

On the headset, in BitBrowser or the Quest browser, open
`http://192.168.68.85:8898/`. It has the drop page, and "Download the newest
test build" (`/apk`) gives the newest `bitbrowser-*.apk`. The headset's log
lands in `headset.log`, and its notes and screenshots in `inbox/`.

If a firewall is on: `sudo ufw allow from 192.168.68.0/22 to any port 8898 proto tcp`
(owner). Serve the debug log only for test builds: it carries the addresses
visited.

## The short way: a copy of the ThinkPad's tree

If `~/bitbrowser-build` was copied over from the ThinkPad (the owner's rsync,
`out/Lite` left out), steps 1 to 6 are already done. Both checkouts are on
their `bitbrowser` branches with every patch committed, including chromium
0016 and wolvic 0025. The engine's `out/Default` is built up to the change
before them. The Android SDK and Meta's SDK came with the copy.

Take the heavy lock only for the two build commands, not for the checks
around them: other sessions' checks wait on it.

```bash
export PATH="$HOME/bitbrowser-build/depot_tools:$PATH"
cd ~/bitbrowser-build/chromium/src
git log --oneline -1    # 88bb21f050 BitBrowser: windows shown in VR, ...
cd ~/bitbrowser-build/wolvic
git log --oneline -1    # f56c49c BitBrowser: a window over a world you can type in, ...
```

If the home folder isn't `/home/user`, fix the two paths in
`wolvic/local.properties`, then regenerate the engine's build files
(`gn gen out/Default`, a minute, no lock needed).

The engine, incremental: a handful of files, then the final ThinLTO link.

```bash
cd ~/bitbrowser-build/chromium/src
BITBLOCKS_MEMORY_MAX=48G sh ~/bitbrowser-build/heavy-build.sh autoninja -j 10 -C out/Default content_shell_resources_grit content_aar ui_aar
./fix_aar.sh out/Default/Content.aar && ./fix_aar.sh out/Default/ChromiumUi.aar
cp Content.aar ChromiumUi.aar ~/bitbrowser-build/aar/
cp out/Default/snapshot_blob.bin ~/bitbrowser-build/wolvic/app/src/chromium/assets/snapshot_blob_64.bin
cp out/Default/icudtl.dat out/Default/wolvic.pak ~/bitbrowser-build/wolvic/app/src/chromium/assets/
```

Then step 7 (the APK, with `-PbitbrowserLogTo=` set to the ThinkPad's drop page) and step 8 (copy it into the ThinkPad's `apks-desktop`). Only the Gradle command takes the lock.
On its first run, Gradle downloads JetBrains Runtime 21 for its daemon (from
api.foojay.io, set in `wolvic/gradle/gradle-daemon-jvm.properties`) and its
libraries. Where those downloads aren't allowed, copy `~/.gradle/jdks`,
`~/.gradle/caches` and `~/.gradle/wrapper` from a machine that has built it
(about 9 GB) while no Gradle is running on either machine. Before
serving, check the new engine is in the APK with the `strings` line in
step 7.
