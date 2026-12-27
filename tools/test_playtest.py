"""Synthetic trace checks. Never start a capture in tests."""
import contextlib
import io
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from playtest import FIELDS, SHIPPING, read_pair, report, run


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
        self.assertNotIn("__PAIR__", page)
        self.assertNotIn(str(self.folder), page)
        self.assertIn('"bracket_us": 3000', page)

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
