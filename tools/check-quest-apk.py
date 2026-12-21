"""Verify the Quest APK's Chromium startup files against its ARM64 engine build."""
import argparse
import hashlib
from pathlib import Path
from zipfile import BadZipFile, ZIP_STORED, ZipFile

PAYLOAD = {
    "assets/icudtl.dat": "icudtl.dat",
    "assets/snapshot_blob_64.bin": "snapshot_blob.bin",
    "assets/wolvic.pak": "wolvic.pak",
    "lib/arm64-v8a/libcontent_native.so": "libcontent_native.so",
}


def digest(stream):
    h = hashlib.sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        h.update(chunk)
    return h.digest()


def check(apk, output):
    with ZipFile(apk) as package:
        names = package.namelist()
        for name, source in PAYLOAD.items():
            if names.count(name) != 1:
                yield f"{name} requires exactly one entry, found {names.count(name)}"
                continue
            info = package.getinfo(name)
            if not info.file_size:
                yield f"{name} is empty"
                continue
            # Android's file descriptor API requires uncompressed APK assets.
            if name.startswith("assets/") and info.compress_type != ZIP_STORED:
                yield f"{name} is compressed"
            with (output / source).open("rb") as expected, package.open(info) as actual:
                if digest(expected) != digest(actual):
                    yield f"{name} differs from {source}"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("apk", type=Path)
    parser.add_argument("chromium_output", type=Path, help="matching Chromium out/Default")
    args = parser.parse_args()
    try:
        errors = list(check(args.apk, args.chromium_output))
    except (OSError, BadZipFile) as exc:
        parser.exit(1, f"Cannot verify APK: {exc}\n")
    if errors:
        parser.exit(1, "\n".join(errors) + "\n")
    print("All three uncompressed startup assets and the ARM64 engine match Chromium output.")
