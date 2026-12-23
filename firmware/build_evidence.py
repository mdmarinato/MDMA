# SPDX-License-Identifier: GPL-3.0-only
"""Archive local, hash-bound build evidence without changing the firmware."""
import hashlib
import json
from pathlib import Path
import shutil
import tempfile


LINK_ARTIFACTS = ("dinghy.elf", "mdma.map", "dinghy.dis")


def sha256(path):
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(block)
    return result.hexdigest()


def json_bytes(value):
    return (json.dumps(value, sort_keys=True, indent=2) + "\n").encode()


def archive(out, build, package, image_sha, memory, provenance):
    """Publish a complete local evidence set; never overwrite an earlier run."""
    if not package.is_file() or sha256(package) != image_sha:
        raise ValueError("Firmware digest does not match the evidence key")
    for name in LINK_ARTIFACTS:
        path = build / name
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing or empty linked artifact: {name}")
    root = out / "symbols" / image_sha
    root.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root, prefix=".stage-") as tmp:
        stage = Path(tmp) / "record"
        stage.mkdir()
        names = (*LINK_ARTIFACTS, package.name, "memory.json", "SHA256SUMS")
        for name in LINK_ARTIFACTS:
            shutil.copyfile(build / name, stage / name)
        shutil.copyfile(package, stage / package.name)
        if sha256(stage / package.name) != image_sha:
            raise ValueError("Firmware changed while archiving")
        (stage / "memory.json").write_bytes(json_bytes(dict(sha256=image_sha, **memory)))
        (stage / "SHA256SUMS").write_text(f"{image_sha}  {package.name}\n")
        manifest = {
            "format": 1,
            "firmware_sha256": image_sha,
            "provenance": provenance,
            "files": {name: {"sha256": sha256(stage / name),
                             "bytes": (stage / name).stat().st_size} for name in names},
        }
        (stage / "evidence.json").write_bytes(json_bytes(manifest))
        destination = root / sha256(stage / "evidence.json")
        try:
            stage.rename(destination)
        except OSError:
            # An identical run may already exist. Reject anything incomplete
            # or damaged instead of silently accepting/overwriting it.
            if (not destination.is_dir() or
                any(not (destination / name).is_file() or
                    sha256(destination / name) != sha256(stage / name)
                    for name in (*names, "evidence.json"))):
                raise
        return destination
