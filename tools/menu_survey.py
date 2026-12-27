"""Player-operated, menu-only OBSE64 test. The default operation is read-only."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import sys
from tempfile import NamedTemporaryFile
import time

from phase0 import (EXE, LOADER, RUNTIME, SHIPPING, SURVEY, check_install, check_log,
                    digest, find_game, inventory)

BUILD_DIR = Path(__file__).resolve().parents[1] / "build"
BINARY = BUILD_DIR / "discovery" / SURVEY
PENDING = BUILD_DIR / "pending-survey.json"
LOGS = Path.home() / "Documents/My Games/Oblivion Remastered/OBSE/Logs"
# Fingerprints of the two extender files used for the R01/R02 configuration.
EXTENDER = {LOADER: "22ef259680e48ef4a22519f1bf5e1b27b1e8a23987e667bff5a11f4cb9b38f96",
            RUNTIME: "0463aa37eaedab4c5d1df1b92fe6bdfe0cd32d8c179a0b7b46385512fa624907"}


def require_closed():
    shell = Path(os.environ["SystemRoot"]) / "System32/WindowsPowerShell/v1.0/powershell.exe"
    names = ",".join(f"'{name}'" for name in (Path(EXE).stem, "OblivionRemastered", Path(LOADER).stem))
    query = ("$ErrorActionPreference='Stop'; foreach($n in @(" + names +
             ")){if([Diagnostics.Process]::GetProcessesByName($n).Length){exit 2}}; exit 0")
    status = subprocess.run([shell, "-NoProfile", "-NonInteractive", "-Command", query]).returncode
    if status:
        raise ValueError("Close Oblivion and its loader, then retry. Cannot confirm both are closed.")


def destination(game):
    win = game / "OblivionRemastered/Binaries/Win64"
    folder = win / "OBSE/Plugins"
    for path in (folder.parent, folder, folder / SURVEY):
        if os.path.lexists(path) and (path.is_symlink() or
                getattr(path.lstat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT):
            raise ValueError("Linked OBSE path. Use the manual inspection procedure.")
    return folder / SURVEY


def preflight(game):
    target = destination(game)
    if PENDING.exists():
        raise ValueError("Pending survey. Close the game and run Survey.cmd to check cleanup.")
    state = inventory(game)
    check_install(state, "extender", None, target)
    if state["shipping_sha256"] != SHIPPING:
        raise ValueError("Shipping file changed. Recheck the build before testing.")
    win = target.parents[2]
    for name, expected in EXTENDER.items():
        if digest(win / name) != expected:
            raise ValueError("Extender files differ from the reviewed pair.")
    if not BINARY.is_file() or not (LOGS / "obse64.txt").is_file():
        raise ValueError("Check build/discovery and the OBSE log directory before testing.")
    if os.path.lexists(target):
        raise ValueError("The destination already exists.")
    require_closed()
    return target


def identity(path):
    info = path.stat()
    if not info.st_ino or not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError("Cannot verify a unique survey file.")
    return [info.st_dev, info.st_ino]


def stage(target):
    # Never write through an existing file. Only the fixed diagnostic path is eligible.
    expected = digest(BINARY)
    created = 0
    for directory in (target.parent.parent, target.parent):
        if not directory.exists():
            directory.mkdir()
            created += 1
    # Finish the copy under a non-DLL name before making it visible to the loader.
    temp = NamedTemporaryFile(dir=target.parent, suffix=".tmp", delete=False)
    try:
        with temp:
            temp.write(BINARY.read_bytes())
        source = Path(temp.name)
        if digest(source) != expected:
            raise ValueError("Survey binary changed during staging.")
        with PENDING.open("x", encoding="utf-8") as manifest:
            json.dump(dict(file=identity(source), sha256=expected, created=created), manifest)
        try:
            if os.name == "nt":
                source.rename(target)  # Windows refuses to overwrite an existing path.
                return
            os.link(source, target)  # Same no-replace guarantee on POSIX test hosts.
        except OSError:
            PENDING.unlink()
            raise
    finally:
        Path(temp.name).unlink(missing_ok=True)


def cleanup(game):
    require_closed()
    target = destination(game)
    record = json.loads(PENDING.read_text(encoding="utf-8"))
    if (not isinstance(record, dict) or type(record.get("created")) is not int or
            not 0 <= record["created"] <= 2 or record.get("file") != identity(target) or
            record.get("sha256") != digest(target)):
        raise ValueError("Survey file changed. Preserved it and the manifest for inspection.")
    target.unlink()
    for directory in [target.parent, target.parent.parent][:record["created"]]:
        try:
            directory.rmdir()  # Only empty directories created for this trial.
        except OSError:
            break
    PENDING.unlink()
    print("Removed the temporary survey DLL.")


def check_report(before, since):
    log = (LOGS / "obse64.txt").read_text(encoding="utf-8", errors="replace")
    check_log(log, "survey", since)
    reports = set(LOGS.glob("RealblivionSurvey-*.txt")) - before
    if len(reports) != 1:
        raise ValueError("Expected one new survey report. Check the local OBSE logs.")
    path = reports.pop()
    report = path.read_text(encoding="ascii")
    if path.stat().st_mtime < since.timestamp() or not re.fullmatch(
            r"RealblivionSurvey 1\nstatus ([a-z-]+)\nexamined \d+\nunreadable \d+\n"
            r"elapsed_ms \d+\n(?:candidate [A-Za-z0-9_]+\.[A-Za-z0-9_]+\n)*", report):
        raise ValueError("Stale or incomplete survey report. Inspect the local file.")
    print("New survey report found.", report.splitlines()[1], "|", report.count("candidate "), "candidates")
    print("The report still needs review. No damage timing was measured.")


def run(game):
    if PENDING.exists():
        print("Previous test interrupted. Checking cleanup only. No game launch.")
        cleanup(game)
        return
    print("Realblivion | Menu survey\nClose Oblivion and leave Steam open. Keep this window open.\n"
          "This temporarily installs RealblivionSurvey.dll and starts OBSE64.\n"
          "Reach the full main menu and quit. Do not load a save.")
    if input("Type Y to start, or press Enter to cancel: ").strip().lower() != "y":
        return
    target = preflight(game)
    win = target.parents[2]
    before = set(LOGS.glob("RealblivionSurvey-*.txt"))
    stage(target)
    try:
        check_install(inventory(game), "survey", BINARY, target)
        since = datetime.now(timezone.utc)
        time.sleep(1.05)  # The runtime header has whole-second timestamps.
        require_closed()
        loader = subprocess.Popen([win / LOADER], cwd=win)
        input("After quitting from the menu and waiting for the game to close, press Enter here.")
        if loader.poll() is None:
            raise ValueError("The loader is still open.")
        require_closed()
        check_report(before, since)
    finally:
        cleanup(game)
    check_install(inventory(game), "rollback", None, target)
    print("No plugin DLLs remain. A separate extender-only launch can verify startup again.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", action="store_true", help="Offer the player a temporary menu test")
    args = parser.parse_args()
    try:
        if args.run:
            run(find_game())
        else:
            preflight(find_game())
            print("Preflight passed. No files changed and no game launched.")
    except (ValueError, KeyError, TypeError, OSError, EOFError, KeyboardInterrupt) as error:
        print("Survey stopped.", error)
        if PENDING.exists():
            print("Cleanup pending. Close the game and run Survey.cmd again before playing.")
        sys.exit(1)
