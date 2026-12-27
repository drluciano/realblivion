"""Synthetic controls. These tests do not establish in-game compatibility."""
from datetime import datetime, timezone
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from phase0 import EXE, LOADER, ORDER, PROBE, RUNTIME, SHIPPING, SURVEY
from phase0 import check_install, check_log, inventory, master_first

SINCE = datetime(2025, 1, 1, tzinfo=timezone.utc)
HEADER = "OBSE64 runtime: initialize (version = 0.2.2 12000690 2025-01-02 00:00:00, os = test)\n"
PRE = HEADER + "preinit complete\n"
LOAD = 'loading plugin "RealblivionProbe"\n'
OK = "plugin RealblivionProbe.dll (00000001 RealblivionProbe 00000001) loaded correctly (handle 1)\n"
END = "init complete\ndispatch message (2) to plugin listeners\n"


class LogTest(unittest.TestCase):
    def test_survey_is_independent(self):
        survey = (PRE + LOAD + OK + END).replace("RealblivionProbe", "RealblivionSurvey")
        self.assertEqual(check_log(survey, "survey", SINCE).day, 2)
        for mode in ("extender", "probe", "rollback"):
            with self.assertRaises(ValueError):
                check_log(survey, mode, SINCE)
        with self.assertRaises(ValueError):
            check_log(PRE + LOAD + OK + END, "survey", SINCE)

    def test_ordered_runs(self):
        self.assertEqual(check_log(PRE + LOAD + OK + END, "probe", SINCE).day, 2)
        for mode in ("extender", "rollback"):
            self.assertEqual(check_log(PRE + END, mode, SINCE).day, 2)

    def test_misleading_evidence(self):
        for log in (PRE + OK + END, PRE + LOAD + OK, PRE + LOAD * 2 + OK + END,
                    PRE + OK + LOAD + END, PRE + LOAD + OK * 2 + END,
                    PRE.replace("12000690", "12000660") + LOAD + OK + END,
                    PRE.replace("0.2.2 ", "0.2.1 ") + LOAD + OK + END,
                    PRE + LOAD + OK + END + HEADER):
            with self.subTest(log=log), self.assertRaises(ValueError):
                check_log(log, "probe", SINCE)

    def test_stale_log_and_residual_probe(self):
        with self.assertRaises(ValueError):
            check_log(PRE + END, "extender", SINCE.replace(year=2026))
        with self.assertRaises(ValueError):
            check_log(PRE + "checking plugin RealblivionProbe.dll\n" + END, "rollback", SINCE)
        with self.assertRaises(ValueError):
            check_log(PRE + "checking plugin Other.dll\n" + END, "extender", SINCE)
        with self.assertRaises(ValueError):
            check_log(PRE + END, "extender", SINCE.replace(day=2))

    def test_crash_after_initialization_does_not_pass(self):
        for mode, events in (("extender", ""), ("probe", LOAD + OK)):
            with self.assertRaises(ValueError):
                check_log(PRE + events + "init complete\n", mode, SINCE)


class InventoryTest(unittest.TestCase):
    def test_load_order_control(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "Plugins.txt"
            self.assertFalse(master_first(path))
            path.write_text("## generated\nAltarDeluxe.esp\nOblivion.esm\n")
            self.assertFalse(master_first(path))
            path.write_text("## generated\n\nOblivion.esm\nAltarDeluxe.esp\n", encoding="utf-8-sig")
            self.assertTrue(master_first(path))

    def test_synthetic_install_and_removal(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            game = root / "common/Oblivion Remastered"
            bin_dir = game / "OblivionRemastered/Binaries/Win64"
            plugins = bin_dir / "OBSE/Plugins"
            plugins.mkdir(parents=True)
            (root / "appmanifest_2623190.acf").write_text(
                '"appid" "2623190"\n"installdir" "Oblivion Remastered"\n"buildid" "19115871"')
            (bin_dir / EXE).write_bytes("\0" "1.512.105.0\0".encode("utf-16le"))
            (game / ORDER).parent.mkdir(parents=True)
            (game / ORDER).write_text("Oblivion.esm\n")
            binary = root / PROBE
            installed = plugins / PROBE
            with self.assertRaises(ValueError):
                check_install(inventory(game), "extender", None, installed)
            (bin_dir / LOADER).touch()
            (bin_dir / RUNTIME).touch()
            check_install(inventory(game), "extender", None, installed)
            binary.write_bytes(b"test")
            installed.write_bytes(b"mismatch")
            with self.assertRaises(ValueError):
                check_install(inventory(game), "probe", binary, installed)
            installed.write_bytes(binary.read_bytes())
            check_install(inventory(game), "probe", binary, installed)
            with self.assertRaises(ValueError):
                check_install(inventory(game), "rollback", None, installed)
            installed.unlink()
            check_install(inventory(game), "rollback", None, installed)
            survey = plugins / SURVEY
            survey.write_bytes(binary.read_bytes())
            state = inventory(game)
            with self.assertRaises(ValueError):
                check_install(state, "survey", binary, survey)
            state["shipping_sha256"] = SHIPPING
            check_install(state, "survey", binary, survey)
            with self.assertRaises(ValueError):
                check_install(state, "probe", binary, survey)
            survey.unlink()
            (plugins / "Extra.dll").touch()
            with self.assertRaises(ValueError):
                check_install(inventory(game), "extender", None, installed)


if __name__ == "__main__":
    unittest.main()
