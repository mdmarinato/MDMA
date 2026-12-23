# SPDX-License-Identifier: GPL-3.0-only
"""Offline fixture: exact map name, immutable records, digest and missing inputs."""
from pathlib import Path
import json
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build_evidence import archive, sha256


class EvidenceTests(unittest.TestCase):
    def test_archives(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            build = root / "link"
            build.mkdir()
            package = build / "mdma-1.2.5.fwsc"
            package.write_bytes(b"firmware fixture")
            actual = sha256(package)
            for name in ("dinghy.elf", "dinghy.dis", "mdma.map"):
                (build / name).write_text(name)
            memory = {"regions": {"Pool": {"bytes": 100, "limit": 200}}}
            metadata = {"source_commit": "fixture", "matches_active_manifest": True}
            out = root / "out"
            record = archive(out, build, package, actual, memory, metadata)
            self.assertEqual(record.parent.name, actual)
            self.assertEqual(record.name, sha256(record / "evidence.json"))
            self.assertEqual((record / "mdma.map").read_text(), "mdma.map")
            self.assertFalse((record / "dinghy.map").exists())
            manifest = json.loads((record / "evidence.json").read_text())
            for name, item in manifest["files"].items():
                self.assertEqual(sha256(record / name), item["sha256"])
                self.assertEqual((record / name).stat().st_size, item["bytes"])
            self.assertEqual(json.loads((record / "memory.json").read_text())["sha256"], actual)
            self.assertEqual(archive(out, build, package, actual, memory, metadata), record)
            alternate = archive(out, build, package, actual, memory, dict(metadata, source_commit="other"))
            self.assertNotEqual(alternate, record)
            self.assertTrue(record.is_dir())
            with self.assertRaises(ValueError):
                archive(out, build, package, "0" * 64, memory, metadata)
            (build / "mdma.map").rename(build / "dinghy.map")
            with self.assertRaisesRegex(ValueError, "mdma.map"):
                archive(out, build, package, actual, memory, metadata)
            self.assertEqual(len(list(record.parent.iterdir())), 2)
            (build / "dinghy.map").rename(build / "mdma.map")
            (record / "mdma.map").write_text("corrupt previous evidence")
            with self.assertRaises(OSError):
                archive(out, build, package, actual, memory, metadata)
            self.assertEqual((record / "mdma.map").read_text(), "corrupt previous evidence")


if __name__ == "__main__":
    unittest.main()
