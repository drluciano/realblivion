"""Synthetic checks for the offline HUD review. Never open a game or a real trial."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from hud_trace import BUILD, SHIPPING, flashes, scan, timeline


class HudTest(unittest.TestCase):
    def setUp(self):
        self.frames = [[i * 20000, int(4 <= i < 7), 120 if i < 12 else 85] for i in range(42)]

    def test_group_and_compare(self):
        self.frames[29][2] = 78
        self.assertEqual(flashes(self.frames), [
            dict(frame=4, after=29, before_px=120, after_px=85)])

    def test_disappearing_bar_is_different_from_empty(self):
        for row in self.frames[15:]:
            row[2] = 0
        self.assertEqual(flashes(self.frames)[0]["after_px"], 0)
        self.frames[15][2] = None
        self.assertIsNone(flashes(self.frames)[0]["after_px"])

    def test_gap_truncation_and_second_flash(self):
        self.assertIsNone(flashes(self.frames[:25])[0]["after"])
        for row in self.frames[10:]:
            row[0] += 2000000
        self.assertIsNone(flashes(self.frames)[0]["after"])
        for row in self.frames[10:]:
            row[0] -= 2000000
        self.frames[15][1] = self.frames[16][1] = 2
        first, second = flashes(self.frames)
        self.assertIsNone(first["after"])
        self.assertEqual(second["after"], 40)

    def test_single_frame_and_separated_samples(self):
        self.assertEqual(flashes([[0, 1, 0], [100000, 1, 0], [120000, 2, 0]]), [])
        self.assertEqual(flashes([[0, 0, None]]), [])

    @patch("hud_trace.subprocess.run")
    def test_reject_partial_or_invalid_scan(self, run):
        run.return_value.returncode = 0
        for raw in ("0,1,150", "0,1,150\n1,3,0", "0,1,0\n0,1,0", "0,1,151\n1,0,0"):
            run.return_value.stdout = raw
            with self.assertRaises(ValueError):
                scan(Path("."), 2)

    @patch("hud_trace.scan")
    def test_report_unique_frames_no_private_fields(self, scanner):
        with TemporaryDirectory() as tmp:
            trial = Path(tmp)
            build = trial / "build.json"
            build.write_text("{}", encoding="utf-8")
            with self.assertRaises(ValueError):
                timeline(trial)
            scanner.assert_not_called()
            build.write_text(json.dumps(dict(steam_build=BUILD, recorder_version=2,
                                             shipping_sha256=SHIPPING, private="local only")))
            (trial / "presses.csv").write_text("down_us,bracket_us,release_us\n"
                                              "0,900,20000\n55000,1200,30000\n")
            with (trial / "frames.csv").open("w") as stream:
                stream.write("frame,us\n")
                for i, (t, _, _) in enumerate(self.frames):
                    stream.write(f"{i},{t-50000}\n")
                    (trial / f"{i}.jpg").write_bytes(b"\xff\xd8test\xff\xd9")
            scanner.return_value = [row[1:] for row in self.frames]
            data = timeline(trial)
            self.assertEqual(len(data["events"]), 1)
            self.assertEqual(len(data["presses"]), 2)
            page = (trial / "timeline.html").read_text(encoding="utf-8")
            for forbidden in ("local only", str(trial), "__TRACE__"):
                self.assertNotIn(forbidden, page)
            with self.assertRaises(FileExistsError):
                timeline(trial)
