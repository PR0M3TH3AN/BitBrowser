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
gclient runhooks
```

All 16 patches should apply cleanly. If one doesn't, stop and say which.

## 3. The engine build

```bash
cd ~/bitbrowser-build/chromium/src
mkdir -p out/Default && cp ~/Documents/GitHub/BitBrowser/build/args.gn out/Default/args.gn
gn gen out/Default
BITBLOCKS_MEMORY_MAX=48G sh ~/bitbrowser-build/heavy-build.sh autoninja -j 10 -C out/Default content_aar ui_aar
```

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

All 25 patches should apply cleanly.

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

Use the machine's own LAN address in place of `192.168.68.119`: the test build
sends its log there.

```bash
cd ~/bitbrowser-build/wolvic
JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64 sh ~/bitbrowser-build/heavy-build.sh \
  ./gradlew assembleOculusvrArm64ChromiumGenericDebug -PbitbrowserLogTo=http://192.168.68.119:8898
B=~/bitbrowser-build/apks/bitbrowser-windows-$(date +%F).apk
cp app/build/outputs/apk/oculusvrArm64ChromiumGeneric/debug/Wolvic-oculusvr-arm64-chromium-generic-debug.apk "$B"
sha256sum "$B"
unzip -p "$B" lib/arm64-v8a/libcontent_native.so | strings | grep -c "BitBrowser window: opened by"   # 1 or more: the new engine is in it
```

The debug build is signed with `~/.android/debug.keystore`, which Gradle makes
on first use. That's enough to sideload.

## 8. Serve it to the Quest

```bash
cd ~/bitbrowser-build/logs
BITBROWSER_APKS=$HOME/bitbrowser-build/apks python3 ~/Documents/GitHub/BitBrowser/tools/log-collector.py headset.log 8898
```

On the headset, in BitBrowser or the Quest browser, open
`http://192.168.68.119:8898/`. It has the drop page, and "Download the newest
test build" (`/apk`) gives the newest `bitbrowser-*.apk`. The headset's log
lands in `headset.log`, and its notes and screenshots in `inbox/`.

If a firewall is on: `sudo ufw allow from 192.168.68.0/22 to any port 8898 proto tcp`
(owner). Serve the debug log only for test builds: it carries the addresses
visited.
