# Build tools, and how each one is checked

Run this before a build that will be published. It takes seconds and needs no network.

```sh
sh tools/check-build-inputs.sh <android sdk folder> <wolvic folder>
```

It compares five folders with the hashes below and fails on any difference. If one differs, don't publish that
build: find out why first.

## Android SDK and NDK

Checked on 2026-12-21. Each archive was downloaded from `https://dl.google.com/android/repository/`, and its size and
SHA-1 matched Google's list (`repository2-3.xml` in the same place). Then every file inside was compared with the
folder we build from: 23,210 files, all the same.

| Package | Archive | Size | SHA-1, as Google lists it | SHA-256, ours |
|---|---|---|---|---|
| NDK 27.0.12077973 | android-ndk-r27-linux.zip | 663,957,918 | 5e5cd517bdb98d7e0faf2c494a3041291e71bdcc | 2f17eb8bcbfdc40201c0b36e9a70826fcd2524ab7a2a235e2c71186c302da1dc |
| build-tools 35.0.0 | build-tools_r35_linux.zip | 61,958,799 | 2cfaa0bbb2336e9ec18ed3ecea84fa2e2af607bc | bd3a4966912eb8b30ed0d00b0cda6b6543b949d5ffe00bea54c04c81e1561d88 |
| platform android-36, revision 2 | platform-36_r02.zip | 65,878,410 | 2c1a80dd4d9f7d0e6dd336ec603d9b5c55a6f576 | 37607369a28c5b640b3a7998868d45898ebcb777565a0e85f9acf36f29631d2e |
| cmake 3.22.1 | cmake-3.22.1-linux.zip | 22,308,647 | fd0a48b4a758310df8c7aa51f59840ed48fe7ed8 | 9196644852a978012caf7a4067ba1898debf6cc204c3341562771e31080d6869 |

## Meta's Platform SDK

Version 207.0, `ovr_platform_sdk_207.0.zip`, 4,381,448 bytes, downloaded from developers.meta.com on 2026-11-21. SHA-256
`00c4035dce5cda094eaf0272ad70f2deda389c32bf0d3eacc12135c16d385401`. All 270 files match the folder we build from. We
found no hash published by Meta, so this shows the files are what its site gave us and nothing more. The SDK itself
never goes in this repository.

## Folder hashes

| Folder | Files | Hash |
|---|---|---|
| ndk/27.0.12077973 | 8,710 | 05099b409efe909fdfe317930cb35e20e3480c0c1734355f9c4fb8122b22e2a8 |
| build-tools/35.0.0 | 168 | a8333085f00e20484f9dccb95bca5962c17b5b4ed53d0e1010b568822f54eeb6 |
| platforms/android-36 | 11,342 | 9ae14fa9b77c6cd829204fcf9e70c06675691d7738921cb438db95a0f2ab2814 |
| cmake/3.22.1 | 2,990 | 62b120bf4f6a00d14fad5ad549bfb653c929788b53d787529d5922ff1ab591a1 |
| wolvic/third_party/OVRPlatformSDK | 270 | eeec9fc36ff01a06502c6daeb45af7a7e6a81f85cd3e570a771356ca843e7626 |

The script says how a folder's hash is made. When a version changes, check the new archive the same way, then change
both the script and this page.

## What this doesn't cover

- **Gradle's libraries.** Gradle records a hash as it downloads each one. The build doesn't yet compare them with a list
  of ours; Gradle's `verification-metadata.xml` would do that.
- **Chromium's source and toolchains.** The source is git. The other packages have hashes pinned in Chromium's `DEPS`,
  which its own tools check as they download.
