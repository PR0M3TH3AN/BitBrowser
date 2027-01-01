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
    subprocess.run(["git", "apply", here / "api.patch"], cwd=port, check=True)
    for tree, expected in [(base, '6df989f7cb7fe3895c774b0121f591b05d8d1cfd4c52bc255a0d875b2aa2f875'), (port, '4c8d2f548298352dd886dc987b2224e2edc64eb12c411c0aa7bf18cb14d6d7fe')]:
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
    for name in ("old", "bitbrowser", "next", "output"):
        parser.add_argument(name, type=Path)
    with tempfile.TemporaryDirectory() as tmp:
        build(parser.parse_args(), Path(tmp))
