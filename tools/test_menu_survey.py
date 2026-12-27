"""Only synthetic folders and a mock launcher. No real loader or game."""
import contextlib
from datetime import datetime, timezone
import io
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import menu_survey as menu
from test_phase0 import PRE, LOAD, OK, END, SINCE

REPORT = ("RealblivionSurvey 1\nstatus partial-snapshot\nexamined 30\n"
          "unreadable 2\nelapsed_ms 4\ncandidate TestActor.GetHealth\n")


class MenuTest(unittest.TestCase):
    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        stack.enter_context(contextlib.redirect_stdout(io.StringIO()))
        self.root = Path(stack.enter_context(TemporaryDirectory()))
        self.game = self.root / "game"
        self.target = menu.destination(self.game)
        self.win = self.target.parents[2]
        self.win.mkdir(parents=True)
        stack.enter_context(patch.multiple(menu, BINARY=self.root / menu.SURVEY,
                                          PENDING=self.root / "pending.json", LOGS=self.root))
        menu.BINARY.write_bytes(b"synthetic")
        self.closed = stack.enter_context(patch.object(menu, "require_closed"))
        self.launch = stack.enter_context(patch.object(menu.subprocess, "Popen"))
        self.launch.return_value.poll.return_value = 0
        stack.enter_context(patch.object(menu.time, "sleep"))
        stack.enter_context(patch("builtins.input", return_value="y"))

    def test_round_trip_and_interrupted_recovery(self):
        menu.stage(self.target)
        self.assertEqual(self.target.read_bytes(), b"synthetic")
        self.closed.side_effect = ValueError("Still running")
        with self.assertRaises(ValueError):
            menu.run(self.game)
        self.assertTrue(self.target.exists())
        self.closed.side_effect = None
        menu.run(self.game)
        self.assertFalse(self.target.parent.parent.exists())
        self.assertFalse(menu.PENDING.exists())
        self.launch.assert_not_called()

    def test_preserve_existing_tree_and_sibling(self):
        self.target.parent.mkdir(parents=True)
        other = self.target.with_name("keep.txt")
        other.write_bytes(b"existing")
        menu.stage(self.target)
        menu.cleanup(self.game)
        self.assertEqual(other.read_bytes(), b"existing")
        self.assertFalse(self.target.exists())

    def test_refuse_conflict_and_changed_content(self):
        self.target.parent.mkdir(parents=True)
        self.target.write_bytes(b"other")
        with self.assertRaises(FileExistsError):
            menu.stage(self.target)
        self.assertEqual(self.target.read_bytes(), b"other")
        self.assertFalse(menu.PENDING.exists())
        self.target.unlink()
        menu.stage(self.target)
        self.target.write_bytes(b"changed")
        with self.assertRaises(ValueError):
            menu.cleanup(self.game)
        self.assertEqual(self.target.read_bytes(), b"changed")
        self.assertTrue(menu.PENDING.exists())

    def test_malformed_record_leaves_files_intact(self):
        menu.stage(self.target)
        menu.PENDING.write_text("{}")
        with self.assertRaises(ValueError):
            menu.cleanup(self.game)
        self.assertTrue(self.target.exists())
        self.assertTrue(menu.PENDING.exists())

    def test_same_bytes_different_file(self):
        menu.stage(self.target)
        self.target.rename(self.target.with_suffix(".old"))
        self.target.write_bytes(b"synthetic")
        with self.assertRaises(ValueError):
            menu.cleanup(self.game)
        self.assertTrue(self.target.exists())

    @patch("menu_survey.inventory")
    @patch("menu_survey.check_install")
    @patch("menu_survey.preflight")
    def test_loader_failure_cleans_up(self, preflight, check, inventory):
        preflight.return_value = self.target
        self.launch.side_effect = OSError("Cannot launch")
        with self.assertRaises(OSError):
            menu.run(self.game)
        self.assertFalse(self.target.exists())
        self.assertFalse(menu.PENDING.exists())

    @patch("menu_survey.inventory")
    @patch("menu_survey.check_install")
    @patch("menu_survey.preflight")
    @patch("menu_survey.check_report")
    def test_private_run_flow(self, report, preflight, check, inventory):
        preflight.return_value = self.target
        menu.run(self.game)
        self.launch.assert_called_once_with([self.win / menu.LOADER], cwd=self.win)
        report.assert_called_once()
        self.assertEqual([c.args[1] for c in check.call_args_list], ["survey", "rollback"])
        self.assertFalse(self.target.exists())

    def test_one_new_report_with_matching_launch(self):
        log = (PRE + LOAD + OK + END).replace("RealblivionProbe", "RealblivionSurvey")
        (self.root / "obse64.txt").write_text(log)
        file = self.root / "RealblivionSurvey-1.txt"
        file.write_text(REPORT)
        menu.check_report(set(), SINCE)
        with self.assertRaises(ValueError):
            menu.check_report({file}, SINCE)
        with self.assertRaises(ValueError):
            menu.check_report(set(), datetime.now(timezone.utc))
        file.write_text(REPORT[:35])
        with self.assertRaises(ValueError):
            menu.check_report(set(), SINCE)

    @patch("menu_survey.inventory")
    def test_wrong_build_never_installs(self, inventory):
        inventory.return_value = dict(oblivion_master_first=True, steam_build="other")
        with self.assertRaises(ValueError):
            menu.run(self.game)
        self.assertFalse(self.target.exists())
        self.launch.assert_not_called()

    def test_no_launch_without_consent(self):
        with patch("builtins.input", return_value=""), patch.object(menu, "preflight") as preflight:
            menu.run(self.game)
        preflight.assert_not_called()
        self.launch.assert_not_called()
