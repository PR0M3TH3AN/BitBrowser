"""python3 -m unittest discover -s tests/release"""
import importlib.util
import pathlib
import unittest

FILE = pathlib.Path(__file__).resolve().parents[2] / "tools/release-check.py"
spec = importlib.util.spec_from_file_location("release_check", FILE)
rc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rc)

ROWS = """
| 2027-01-02-back | 40 | 2027-01-01 | pass | 0 | untried | |
| 2027-01-02-new | 30 | own | pass | 0 | untried | |
| 2027-01-01-bad | 20 | own | pass | 0 | crashed | the owner |
| 2027-01-01 | 10 | own | pass | 2 | confirmed | the owner |
"""


class ReleaseCheck(unittest.TestCase):
    def offer(self, build, back, first=False, rows=ROWS):
        return list(rc.offer(rc.table(rows), build, back, first))

    def test_a_first_try_with_a_way_back_that_is_known_to_start(self):
        self.assertEqual([], list(rc.sound(rc.table(ROWS))))
        self.assertEqual([], self.offer("2027-01-02-new", "2027-01-02-back", True))

    def test_nothing_untried_as_an_ordinary_update(self):
        self.assertIn("hasn't been started twice", self.offer("2027-01-02-new", "2027-01-02-back")[0])

    def test_never_one_that_crashed(self):
        self.assertIn("crashes at startup", self.offer("2027-01-01-bad", "2027-01-02-back", True)[0])

    def test_the_way_back_installs_over_it_and_is_known_to_start(self):
        self.assertIn("isn't higher", self.offer("2027-01-02-new", "2027-01-01", True)[0])
        self.assertIn("known to start", self.offer("2027-01-01", "2027-01-02-new")[0])

    def test_tests_and_starts_are_two_things(self):
        self.assertEqual([], self.offer("2027-01-01", "2027-01-02-back"))
        failed = ROWS.replace("| 30 | own | pass", "| 30 | own | fail")
        self.assertIn("tests", self.offer("2027-01-02-new", "2027-01-02-back", True, failed)[0])

    def test_confirmed_needs_two_starts(self):
        self.assertIn("two starts", list(rc.sound(rc.table(ROWS.replace("| 2 | confirmed", "| 1 | confirmed"))))[0])

    def test_the_site_offers_nothing_that_crashed(self):
        feed = {"name": "bitbrowser-dev-2027-01-01-bad.apk", "url": "u"}
        self.assertEqual(2, len(list(rc.site(rc.table(ROWS), feed, "another file"))))

    def test_engine_and_app_apart(self):
        self.assertTrue(rc.mixed(["patches/chromium/1.patch", "patches/wolvic/2.patch"]))
        self.assertFalse(rc.mixed(["patches/wolvic/2.patch", "docs/a.md"]))


if __name__ == "__main__":
    unittest.main()
