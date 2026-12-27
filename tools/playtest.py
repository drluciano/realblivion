"""Run an owner-initiated, two-swing Windows trial or review a saved pair locally."""
import argparse
import csv
from datetime import datetime, timezone
import json
from pathlib import Path
from statistics import median
import subprocess
import sys

from phase0 import BUILD, EXE, SHIPPING, find_game, inventory

ROOT = Path(__file__).resolve().parents[1]
CAPTURE = ROOT / "build/phase0/RealblivionPlaytest.exe"
FIELDS = ["swing", "frame", "us", "bracket_us", "release_us", "down_us"]


def read_pair(folder):
    swings = [[], []]
    with (folder / "frames.csv").open("r", newline="", encoding="ascii") as f:
        rows = csv.reader(f)
        if next(rows, []) != FIELDS:
            raise ValueError("Unexpected trace header.")
        for i, values in enumerate(rows):
            if len(values) != len(FIELDS) or i >= 240:
                raise ValueError("Unexpected trace size.")
            trial, index, time, bracket, release, down = map(int, values)
            if trial not in (1, 2) or (trial == 1 and swings[1]) or index != i:
                raise ValueError("Missing or reordered frames.")
            samples = swings[trial - 1]
            if not (-250000 <= time <= 30000000 and 0 < bracket <= 30000000 and
                    0 < release <= 30000000 and 0 <= down <= 30000000):
                raise ValueError("Invalid clock.")
            if samples and (time <= samples[-1][1] or samples[-1][2:] != [bracket, release, down]):
                raise ValueError("Non-monotonic frames or inconsistent click.")
            with (folder / f"{index}.jpg").open("rb") as image:
                if image.read(2) != b"\xff\xd8":
                    raise ValueError("Missing JPEG header.")
                image.seek(-2, 2)
                if image.read() != b"\xff\xd9":
                    raise ValueError("Incomplete JPEG.")
            samples.append([index, time, bracket, release, down])
    result = []
    for i, frames in enumerate(swings):
        if len(frames) < 8 or frames[0][1] >= -frames[0][2] or frames[-1][1] < 1400000:
            raise ValueError("Missing one of the two complete swing windows.")
        _, _, bracket, release, down = frames[0]
        if (i == 0 and down != 0) or (i == 1 and down < 2000000):
            raise ValueError("Check the gap between attacks.")
        gaps = [b[1] - a[1] for a, b in zip(frames, frames[1:])]
        result.append(dict(down_us=down, bracket_us=bracket, release_us=release,
                           median_gap_us=median(gaps), max_gap_us=max(gaps),
                           frames=[row[:2] for row in frames]))
    return result


def report(folder):
    pair = read_pair(folder)
    for number, s in enumerate(pair, 1):
        print(f"Swing {number} | {len(s['frames'])} images | "
              f"click uncertainty {s['bracket_us']/1000:.1f} ms | "
              f"median / largest image gap {s['median_gap_us']/1000:.1f} / "
              f"{s['max_gap_us']/1000:.1f} ms")
    template = (ROOT / "playtest/review.html").read_text(encoding="utf-8")
    # The template receives numbers and fixed field names only.
    output = folder / "review.html"
    with output.open("x", encoding="utf-8") as dest:
        dest.write(template.replace("__PAIR__", json.dumps(pair)))
    print("Local comparison saved in", output)


def run(game):
    if not CAPTURE.is_file():
        raise ValueError("Build the playtest executable first. See docs/PHASE0.md.")
    state = inventory(game)
    if state["shipping_sha256"] != SHIPPING or state["steam_build"] != BUILD:
        raise ValueError("Game build changed. Recheck the baseline before testing.")
    folder = ROOT / "build/playtests" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S_%fZ")
    folder.parent.mkdir(parents=True, exist_ok=True)
    print("Realblivion | Phase 0 | Two first-person sword swings\n"
          "F8 starts a private game-window capture. Only the short swing windows are saved.\n"
          "No audio, control of the game or uploads. Close this window to quit.", flush=True)
    exe = game / "OblivionRemastered/Binaries/Win64" / EXE
    status = subprocess.run([CAPTURE, "--capture", exe.resolve(), folder], check=False)
    if status.returncode:
        raise ValueError("Pair unavailable. No successful result recorded.")
    with (folder / "build.json").open("x", encoding="utf-8") as dest:
        json.dump(state, dest, indent=2)
    report(folder)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    options = parser.add_mutually_exclusive_group()
    options.add_argument("--game", type=Path, help="Steam game root")
    options.add_argument("--review", type=Path, help="Make a review page for an existing capture")
    args = parser.parse_args()
    try:
        if args.review:
            report(args.review)
        else:
            run(args.game or find_game())
    except (ValueError, OSError, csv.Error) as e:
        sys.exit(str(e))
