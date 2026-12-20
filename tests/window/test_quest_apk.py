"""Small synthetic packages exercise the verifier without requiring a Chromium build."""
import runpy
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZIP_STORED

checker = runpy.run_path(str(Path(__file__).resolve().parents[2] / "tools/check-quest-apk.py"))


class QuestStartup(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.out = Path(work.name)
        self.apk = self.out / "test.apk"
        for filename in checker["PAYLOAD"].values():
            (self.out / filename).write_bytes(filename.encode())

    def verify(self, fault=None, target=None):
        with ZipFile(self.apk, "w") as apk:
            for name, source in checker["PAYLOAD"].items():
                mode = ZIP_STORED if name.startswith("assets/") else ZIP_DEFLATED
                data = source.encode()
                if target == name:
                    if fault == "missing":
                        continue
                    if fault == "empty":
                        data = b""
                    if fault == "stale":
                        data = b"wrong build"
                    if fault == "compressed":
                        mode = ZIP_DEFLATED
                apk.writestr(name, data, mode)
        return list(checker["check"](self.apk, self.out))

    def test_complete(self):
        self.assertEqual(self.verify(), [])

    def test_incomplete(self):
        for name in checker["PAYLOAD"]:
            for fault in ("missing", "empty", "stale", "compressed"):
                if fault == "compressed" and not name.startswith("assets/"):
                    continue
                with self.subTest(name=name, fault=fault):
                    errors = self.verify(fault, name)
                    self.assertEqual(len(errors), 1)
                    self.assertIn(name, errors[0])


if __name__ == "__main__":
    unittest.main()
