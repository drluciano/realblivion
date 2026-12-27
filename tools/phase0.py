"""Read-only Phase 0 checks for the Windows Steam build. Python 3.10+."""
import argparse
import hashlib
import mmap
import os
from pathlib import Path
import re
import sys
from datetime import datetime, timezone

VERSION = "1.512.105.0"
BUILD = "19115871"
SHIPPING = "b7be7e6ebe9424f6fdf274f5e7a59372de103e043ab5b66c60e021c0c89df457"
PROBE = "RealblivionProbe.dll"
SURVEY = "RealblivionSurvey.dll"
PLUGINS = {"probe": PROBE, "survey": SURVEY}
RUNTIME = "obse64_1_512_105.dll"
LOADER = "obse64_loader.exe"
EXE = "OblivionRemastered-Win64-Shipping.exe"
ORDER = "OblivionRemastered/Content/Dev/ObvData/Data/Plugins.txt"


def master_first(path):
    if not path.is_file():
        return False
    entries = (s.strip() for s in path.read_text(encoding="utf-8-sig").splitlines())
    first = next((s for s in entries if s and not s.startswith(("#", ";"))), "")
    return first.lower() == "oblivion.esm"


def find_game():
    # Use the Steam library metadata, never search the entire disk.
    steam = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / "Steam"
    libs = steam / "steamapps/libraryfolders.vdf"
    paths = {steam}
    if libs.is_file():
        for name in re.findall(r'"path"\s+"([^"]+)"', libs.read_text(encoding="utf-8")):
            paths.add(Path(name.replace("\\\\", "\\")))
    games = [p / "steamapps/common/Oblivion Remastered" for p in paths
             if (p / "steamapps/appmanifest_2623190.acf").is_file()]
    if len(games) != 1:
        raise ValueError("Specify exactly one Steam game directory with --game.")
    return games[0]


def digest(path):
    with path.open("rb") as source:
        h = hashlib.sha256()
        for block in iter(lambda: source.read(1024 * 1024), b""):
            h.update(block)
        return h.hexdigest()


def inventory(game):
    exe_dir = game / "OblivionRemastered/Binaries/Win64"
    exe = exe_dir / EXE
    manifest = (game.parent.parent / "appmanifest_2623190.acf").read_text(encoding="utf-8")
    fields = dict(re.findall(r'"(\w+)"\s+"([^"]*)"', manifest))
    if fields.get("appid") != "2623190" or fields.get("installdir") != game.name:
        raise ValueError("Manifest does not identify the selected game.")
    with exe.open("rb") as src, mmap.mmap(src.fileno(), 0, access=mmap.ACCESS_READ) as view:
        marker = view.find(("\0" + VERSION + "\0").encode("utf-16le")) >= 0
    plugins = exe_dir / "OBSE/Plugins"
    dlls = sorted(p.name.lower() for p in plugins.glob("*.dll") if p.is_file())
    return {
        "steam_build": fields.get("buildid", "unknown"),
        "expected_version_string": marker,
        "shipping_sha256": digest(exe),
        "oblivion_master_first": master_first(game / ORDER),
        "loader": (exe_dir / LOADER).is_file(),
        "runtime": (exe_dir / RUNTIME).is_file(),
        "other_extender_runtimes": sum(p.name.lower() != RUNTIME for p in exe_dir.glob("obse64_*.dll")),
        "plugin_count": len(dlls),
        "probe": PROBE.lower() in dlls,
        "survey": SURVEY.lower() in dlls,
    }


def check_install(state, mode, binary, installed):
    if not state["oblivion_master_first"]:
        raise ValueError("Cannot confirm Oblivion.esm first. Check the active game data load order.")
    if state["steam_build"] != BUILD or not state["expected_version_string"]:
        raise ValueError("Unreviewed game build. Check compatibility before launching.")
    if not state["loader"] or not state["runtime"] or state["other_extender_runtimes"]:
        raise ValueError("Expected the OBSE64 loader and only the 1.512.105 runtime.")
    if mode == "survey" and state["shipping_sha256"] != SHIPPING:
        raise ValueError("Survey requires the exact reviewed shipping executable.")
    if state["plugin_count"] != int(mode in PLUGINS) or any(
            state[name] != (mode == name) for name in PLUGINS):
        raise ValueError("Unexpected set of OBSE plugin DLLs for this run.")
    if mode in PLUGINS and (binary is None or not binary.is_file() or
                           installed.name != PLUGINS[mode] or digest(binary) != digest(installed)):
        raise ValueError("Supply the matching original DLL with --binary.")


def check_log(text, mode, since):
    # Require the actual initialization sequence, not just a DLL scanner entry.
    starts = re.findall(r"OBSE64 runtime: initialize \(version = (\S+) (\w+) "
                        r"(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d)", text)
    if len(starts) != 1 or starts[0][:2] != ("0.2.2", "12000690"):
        raise ValueError("Missing, ambiguous or unexpected OBSE runtime header.")
    launched = datetime.strptime(starts[0][2], "%Y-%m-%d %H:%M:%S").replace(tzinfo=timezone.utc)
    if launched <= since or launched > datetime.now(timezone.utc):
        raise ValueError("Runtime log is stale or dated in the future.")
    sequence = [r"OBSE64 runtime: initialize", r"\bpreinit complete\b"]
    for name, dll in PLUGINS.items():
        stem = Path(dll).stem
        if mode == name:
            sequence += [rf'\bloading plugin "{stem}"',
                         rf"plugin {re.escape(dll)} \(00000001 {stem} 00000001\) loaded correctly"]
        elif stem.lower() in text.lower():
            raise ValueError("Unexpected diagnostic in runtime log.")
    if text.count("loaded correctly") != int(mode in PLUGINS):
        raise ValueError("Unexpected number of successful plugins.")
    scanned = re.findall(r"\bchecking plugin (.+)", text)
    if any(mode not in PLUGINS or name.strip().lower() != PLUGINS[mode].lower() for name in scanned):
        raise ValueError("Unexpected plugin scanned during this launch.")
    # Both failed launches reached init complete before crashing while loading forms.
    sequence += [r"\binit complete\b", r"dispatch message \(2\) to plugin listeners"]
    end = 0
    for pattern in sequence:
        hits = list(re.finditer(pattern, text))
        if len(hits) != 1 or hits[0].start() < end:
            raise ValueError("Missing, duplicate or out-of-order initialization evidence.")
        end = hits[0].end()
    return launched


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, help="Steam game root, auto-detected by default")
    parser.add_argument("--check", choices=["extender", *PLUGINS, "rollback"])
    parser.add_argument("--binary", type=Path, help="Original build output for a diagnostic run")
    parser.add_argument("--log", type=Path, help="Path to obse64.txt if Documents is redirected")
    parser.add_argument("--since", help="UTC checkpoint from a pre-launch inventory, e.g. 2026-12-26T20:00:00Z")
    args = parser.parse_args()
    game = args.game or find_game()
    state = inventory(game)
    for key, value in state.items():
        print(f"{key}: {value}")
    if args.check:
        if not args.since:
            parser.error("--check requires the --since checkpoint from before this launch.")
        since = datetime.strptime(args.since, "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=timezone.utc)
        installed = game / "OblivionRemastered/Binaries/Win64/OBSE/Plugins" / PLUGINS.get(args.check, PROBE)
        check_install(state, args.check, args.binary, installed)
        log = args.log or Path.home() / "Documents/My Games/Oblivion Remastered/OBSE/Logs/obse64.txt"
        when = check_log(log.read_text(encoding="utf-8", errors="replace"), args.check, since)
        print(f"{args.check}: data loaded for launch at {when.isoformat()}. Confirm menu and exit separately.")
    print("Checkpoint for the next launch:", datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"))


if __name__ == "__main__":
    try:
        main()
    except OSError as exc:
        sys.exit(f"Cannot read required input ({type(exc).__name__}). Check --game, --binary and --log.")
    except ValueError as exc:
        sys.exit(str(exc))
