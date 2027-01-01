"""Build the candidate patch offline from the pinned sparse source trees."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent


def fingerprint(root):
    digest = hashlib.sha256()
    for path in sorted(p for p in root.rglob("*") if p.is_file()):
        digest.update(path.relative_to(root).as_posix().encode() + b"\0")
        digest.update(b"x" if path.stat().st_mode & 0o111 else b"-")
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def build(args, work):
    base, port = work / "a", work / "b"
    for line in (here / "files.txt").read_text().splitlines():
        flags, name = line.split()
        result = port / name
        result.parent.mkdir(parents=True, exist_ok=True)
        source = args.bitbrowser / name
        if flags[0] == "=":
            original = base / name
            original.parent.mkdir(parents=True, exist_ok=True)
            original.write_bytes((args.next / name).read_bytes())
            data = subprocess.check_output(
                ["git", "merge-file", "--ours", "-p", original, args.old / name, source]
            )
        else:
            if (args.next / name).exists():
                raise ValueError(f"File already exists in target: {name}")
            data = source.read_bytes()
        result.write_bytes(data)
        result.chmod(0o755 if flags[1] == "x" else 0o644)
    if args.target == "158":
        patches = [here / "api.patch"]
        expected_base = "6df989f7cb7fe3895c774b0121f591b05d8d1cfd4c52bc255a0d875b2aa2f875"
        expected_port = "4c8d2f548298352dd886dc987b2224e2edc64eb12c411c0aa7bf18cb14d6d7fe"
    else:
        patches = [here.parent / "m159" / "api.patch"]
        expected_base = "1a4b0769896cba1b59ea8466463a1969cca8d4a3be21d7b11c3408abe88f5bd2"
        expected_port = "17553faa68a9d9fa96334e7621d59698cfb475fd5863b9a8fa8176c41d4e91ba"
        if args.target == "159-xr":
            patches.extend([here.parent / "early-fence.patch", here.parent / "foveation-followup.patch"])
            expected_port = "5914605bbbebc001a030f3b623e4809e5c9a058255ed30145fcc4345d6e8f7db"
    subprocess.run(["git", "apply", *patches], cwd=port, check=True)
    for tree, expected in [(base, expected_base), (port, expected_port)]:
        if fingerprint(tree) != expected:
            raise ValueError(f"Wrong {tree.name} tree. Check pinned inputs and patch series.")
    result = subprocess.run(
        ["git", "diff", "--no-index", "--binary", "--full-index", "--no-renames",
         "--no-prefix", "a", "b"], cwd=work, stdout=subprocess.PIPE
    )
    if result.returncode != 1:
        raise RuntimeError("Expected changes between Chromium and the candidate.")
    patch = result.stdout.replace(b"diff --git b/", b"diff --git a/")
    subprocess.run(["git", "apply", "--whitespace=nowarn", "-"], input=patch, cwd=base, check=True)
    if fingerprint(base) != fingerprint(port):
        raise ValueError("Patch failed the round trip.")
    with args.output.open("xb") as out:
        out.write(patch)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", choices=("158", "159", "159-xr"), default="158",
                        help="For both 159 targets use clean 158 and ported 158 as merge inputs.")
    for name in ("old", "bitbrowser", "next", "output"):
        parser.add_argument(name, type=Path)
    with tempfile.TemporaryDirectory() as tmp:
        build(parser.parse_args(), Path(tmp))
