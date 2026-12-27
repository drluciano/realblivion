"""Synthetic trace checks. Never start a capture in tests."""
import contextlib
import io
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from playtest import FIELDS, SHIPPING, read_encounter, read_pair, report, run


class TraceTest(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.csv = self.folder / "frames.csv"
        self.rows = [",".join(FIELDS)]
        for n in (1, 2):
            for us in range(-200000, 1400001, 200000):
                i = len(self.rows) - 1
                self.rows.append(f"{n},{i},{us},3000,42000,{(n-1)*2500000}")
                (self.folder / f"{i}.jpg").write_bytes(b"\xff\xd8test\xff\xd9")
        self.write(self.rows)

    def write(self, rows):
        self.csv.write_text("\n".join(rows), encoding="ascii")

    def test_review_contains_timings_and_no_paths(self):
        s = read_pair(self.folder)
        self.assertEqual(s[1]["down_us"], 2500000)
        self.assertEqual(s[0]["max_gap_us"], 200000)
        with contextlib.redirect_stdout(io.StringIO()):
            report(self.folder)
            with self.assertRaises(FileExistsError):
                report(self.folder)
        page = (self.folder / "review.html").read_text(encoding="utf-8")
        self.assertNotIn("__ENCOUNTER__", page)
        self.assertNotIn(str(self.folder), page)
        self.assertIn('"bracket_us": 3000', page)

    def write_v2(self, presses, timestamps):
        lines = ["down_us,bracket_us,release_us"] + [f"{t},3000,{up}" for t, up in presses]
        (self.folder / "presses.csv").write_text("\n".join(lines), encoding="ascii")
        self.write(["frame,us"] + [f"{i},{t}" for i, t in enumerate(timestamps)])
        for i in range(len(timestamps)):
            (self.folder / f"{i}.jpg").write_bytes(b"\xff\xd8test\xff\xd9")

    def test_v2_rapid_followups_keep_miss_and_share_frames(self):
        presses = [(t, 42000) for t in (0, 2500000, 2800000, 3100000, 3400000, 3700000)]
        stamps = list(range(-200000, 1500000, 100000)) + list(range(2300000, 5200000, 100000))
        self.write_v2(presses, stamps)
        trials = read_encounter(self.folder)
        self.assertEqual(len(trials), 6)
        self.assertEqual(trials[0]["warnings"], [])
        self.assertEqual(trials[1]["nearby"][0], [3, 300000])
        self.assertIn([2, -300000], trials[2]["nearby"])
        self.assertEqual(trials[1]["frames"][5][0], trials[2]["frames"][2][0])
        self.assertEqual(trials[-1]["frames"][-1][1], 1400000)
        with contextlib.redirect_stdout(io.StringIO()):
            report(self.folder)
        page = (self.folder / "review.html").read_text(encoding="utf-8")
        self.assertNotIn("__ENCOUNTER__", page)
        self.assertIn('"down_us": 3700000', page)
        self.assertNotIn("Intended hit", page)

    def test_v2_partial_final_press_keeps_first(self):
        self.write_v2([(0, 50000), (2200000, -1)], list(range(-200000, 1500000, 100000)))
        first, second = read_encounter(self.folder)
        self.assertFalse(first["warnings"])
        self.assertEqual(second["frames"], [])
        self.assertEqual(second["warnings"], ["Incomplete window", "Long or unreleased press"])

    def test_v2_short_lead_and_repeated_clicks(self):
        self.write_v2([(0, 40000), (200000, 50000)], list(range(0, 1700000, 100000)))
        a, b = read_encounter(self.folder)
        self.assertIn("Nearby presses", a["warnings"])
        self.assertIn("Incomplete window", a["warnings"])
        self.assertEqual(b["warnings"], ["Nearby presses"])

    def test_v2_invalid_clocks(self):
        for clicks, frames in [([(0, 50000), (40000, 1000)], [0, 20000]),
                               ([(0, -1), (250000, 40000)], [0, 20000]),
                               ([(1000, 10000)], [0, 20000]),
                               ([(0, 10000)], [20000, 10000])]:
            self.write_v2(clicks, frames)
            with self.assertRaises(ValueError):
                read_encounter(self.folder)

    @patch("playtest.subprocess.run")
    @patch("playtest.inventory")
    @patch("playtest.CAPTURE")
    def test_v2_failed_run_keeps_error_only(self, binary, inventory, launch):
        binary.is_file.return_value = True
        inventory.return_value = dict(steam_build="19115871", shipping_sha256=SHIPPING)
        launch.return_value.returncode = 1
        launch.return_value.stderr = "Game lost focus. No images saved.\n"
        with (patch("playtest.ROOT", self.folder), contextlib.redirect_stdout(io.StringIO()),
              self.assertRaisesRegex(ValueError, "lost focus")):
            run(self.folder)
        logs = list((self.folder / "build/playtests").iterdir())
        self.assertEqual(len(logs), 1)
        self.assertEqual(logs[0].suffix, ".log")
        self.assertIn("lost focus", logs[0].read_text(encoding="utf-8"))

    def test_incomplete_image(self):
        (self.folder / "2.jpg").write_bytes(b"\xff\xd8test")
        with self.assertRaises(ValueError):
            read_pair(self.folder)

    def test_reject_invalid_pairs(self):
        for rows in (self.rows[:10], self.rows[:-1], self.rows[:2] + self.rows[3:],
                     [r.replace("2500000", "500000") for r in self.rows],
                     [r.replace("1,2,200000", "1,2,0") for r in self.rows],
                     [r.replace("1,0,-200000", "1,0,0") for r in self.rows],
                     [r.replace("3000", "<script>") for r in self.rows]):
            self.write(rows)
            with self.assertRaises(ValueError):
                read_pair(self.folder)

    @patch("playtest.subprocess.run")
    @patch("playtest.inventory")
    @patch("playtest.CAPTURE")
    def test_unknown_build_cannot_start(self, binary, inventory, launch):
        binary.is_file.return_value = True
        for version, digest in (("1", SHIPPING), ("19115871", "different")):
            inventory.return_value = dict(steam_build=version, shipping_sha256=digest)
            with self.assertRaises(ValueError):
                run(self.folder)
        launch.assert_not_called()
