#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble a deterministic source kit from the release and three pinned upstream trees."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import subprocess
import tarfile
from zipfile import ZipFile, ZipInfo

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
PINS = {
    "mdma": "1a60352fe5e93a1977623982e2b1263796ff4a1c",
    "dinghy": "ea1b6bf5973b11f9b4b806d08155602aaa0b505e",
    "router": "db71f370aa3b327e298b818855ba952dd3b9948f",
    "lwip": "77dcd25a72509eb83f72b033d219b1d40cd8eb95",
}
PATHS = {
    "mdma": ["LICENSE", "README.md", "CHANGELOG.md", "Makefile", "docs/build.md",
             "docs/install.md", "docs/backup.md", "docs/licenses.md", "firmware", "tools",
             ":(exclude)firmware/tests/fixtures/*.fwsc"],
    "dinghy": ["LICENSE", "LICENSING.md", "README.md", "build.sh", "tools", "firmware",
               "assets/fonts", "tests"],
    "router": ["LICENSE", "LICENSING.md", "CREDITS.md", "src", ":(exclude)src/boot",
               ":(exclude)src/assets", ":(exclude)src/apps", ":(exclude)src/tests"],
    "lwip": ["COPYING", "src"],
}
IMAGE = "mdma-1.3.0.fwsc"
DIGEST = "a404cb7c10bce4fee64705c964ec359c70f1f539e923322436f546022974c141"
NOTES = "MDMA-1.3.0-NOTICES.md"
KIT = "MDMA-1.3.0-source.zip"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def checked(data, expected, name):
    if sha(data) != expected:
        raise SystemExit(f"Input mismatch: {name}")
    return data


def collect(inputs):
    result = {}
    for name, commit in PINS.items():
        repo = ROOT if name == "mdma" else inputs / name
        raw = subprocess.check_output(["git", "-C", repo, "archive", "--format=tar", commit,
                                       "--", *PATHS[name]])
        with tarfile.open(fileobj=io.BytesIO(raw)) as source:
            for item in source:
                if item.isdir():
                    continue
                if not item.isfile() or item.name.endswith((".fwsc", ".elf", ".o", ".a")):
                    raise SystemExit(f"Unexpected archive entry: {item.name}")
                result[name + "/" + item.name] = (source.extractfile(item).read(), item.mode & 0o111)
    record = json.loads((HERE / "ac79-inputs.json").read_text())
    for filename, entry in record["inputs"].items():
        data = (inputs / "ac79" / filename).read_bytes()
        if len(data) != entry["bytes"]:
            raise SystemExit(f"SDK size mismatch: {filename}")
        result["ac79/" + filename] = (checked(data, entry["sha256"], filename), False)
    terms = result["mdma/firmware/notices/Apache-2.0.txt"][0]
    checked(terms, "c71d239df91726fc519c6eb72d318ec65820627232b2f796219e87dcf35d0ab4", "Apache-2.0")
    result["ac79/LICENSE"] = (terms, False)
    for filename in ("rebuild.py", "ac79-inputs.json", "NOTICES.md"):
        result[filename] = ((HERE / filename).read_bytes(), False)
    result["SHA256SUMS"] = ("".join(f"{sha(data)}  {name}\n" for name, (data, _)
                                     in sorted(result.items())).encode(), False)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    data = checked(args.image.read_bytes(), DIGEST, IMAGE)
    if len(data) != 612252:
        raise SystemExit("Wrong firmware size")
    sources = collect(args.inputs)
    args.out.mkdir()
    with ZipFile(args.out / KIT, "x") as bundle:
        for name, (content, executable) in sorted(sources.items()):
            info = ZipInfo("MDMA-1.3.0-source/" + name)
            info.create_system = 3
            info.external_attr = (0o100755 if executable else 0o100644) << 16
            bundle.writestr(info, content)
    (args.out / "Apache-2.0.txt").write_bytes(sources["ac79/LICENSE"][0])
    (args.out / NOTES).write_bytes(sources["NOTICES.md"][0])
    (args.out / IMAGE).write_bytes(data)
    sums = {p.name: sha(p.read_bytes()) for p in args.out.iterdir()}
    # Cover the unchanged original attachments, including their manifest.
    original = ROOT / "downloads/v1.3.0/SHA256SUMS-RELEASE.txt"
    sums["SHA256SUMS"] = sha(original.read_bytes())
    for line in original.read_text().splitlines():
        digest, name = line.split()
        sums[name] = digest
    (args.out / "SHA256SUMS-STOCK.txt").write_text(
        "".join(f"{digest}  {name}\n" for name, digest in sorted(sums.items())))


if __name__ == "__main__":
    main()
