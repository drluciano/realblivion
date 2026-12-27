"""Record a player-operated sword encounter or review its press windows locally."""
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


def check_image(folder, index):
    with (folder / f"{index}.jpg").open("rb") as image:
        if image.read(2) != b"\xff\xd8":
            raise ValueError("Missing JPEG header.")
        image.seek(-2, 2)
        if image.read() != b"\xff\xd9":
            raise ValueError("Incomplete JPEG.")


def read_pair(folder):
    """Keep existing v1 pairs readable without weakening their checks."""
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
            check_image(folder, index)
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


def rows(folder, filename, columns, limit):
    with (folder / filename).open("r", newline="", encoding="ascii") as f:
        reader = csv.reader(f)
        if next(reader, []) != columns:
            raise ValueError(f"Unexpected {filename} header.")
        for i, values in enumerate(reader):
            if i >= limit or len(values) != len(columns):
                raise ValueError(f"Invalid {filename} row count or width.")
            yield tuple(map(int, values))


def read_encounter(folder):
    """One image timeline, with a separate button clock. A frame can belong to several presses."""
    if not (folder / "presses.csv").exists():
        return [dict(s, nearby=[], warnings=[]) for s in read_pair(folder)]
    inputs = list(rows(folder, "presses.csv", ["down_us", "bracket_us", "release_us"], 128))
    frames = list(rows(folder, "frames.csv", ["frame", "us"], 2100))
    if not inputs or not frames or inputs[0][0] != 0:
        raise ValueError("Missing initial input or image data.")
    for i, (index, t) in enumerate(frames):
        if i != index or not -250000 <= t <= 30100000 or (i and t <= frames[i-1][1]):
            raise ValueError("Invalid image timeline.")
        check_image(folder, index)
    result = []
    for i, (down, bracket, release) in enumerate(inputs):
        if not (0 <= down <= 30000000 and 0 < bracket <= 30000000 and
                (release == -1 or 0 < release <= 30000000 - down)):
            raise ValueError("Invalid input clock.")
        if i:
            last, _, up = inputs[i-1]
            if up == -1 or last >= down or last + up > down - bracket + 1:
                raise ValueError("Inputs out of order or missing a release.")
        clip = []
        for index, t in frames:
            if t < down - 250000:
                continue
            if t > down + 1400000 and (not clip or t > down + 1650000):
                break
            clip.append([index, t - down])
            if t >= down + 1400000:
                break
        gaps = [b[1] - a[1] for a, b in zip(clip, clip[1:])]
        nearby = [[j+1, t-down] for j, (t, _, _) in enumerate(inputs)
                  if i != j and abs(t-down) < 2000000]
        warnings = []
        if nearby:
            warnings.append("Nearby presses")
        if len(clip) < 8 or clip[0][1] >= -bracket or clip[-1][1] < 1400000:
            warnings.append("Incomplete window")
        if release == -1 or release > 1400000:
            warnings.append("Long or unreleased press")
        result.append(dict(down_us=down, bracket_us=bracket, release_us=release,
                           median_gap_us=median(gaps) if gaps else None,
                           max_gap_us=max(gaps, default=None), frames=clip,
                           nearby=nearby, warnings=warnings))
    return result


def report(folder):
    encounter = read_encounter(folder)
    for number, s in enumerate(encounter, 1):
        gaps = (f"{s['median_gap_us']/1000:.1f} / {s['max_gap_us']/1000:.1f} ms"
                if s["max_gap_us"] is not None else "unavailable")
        print(f"Press {number} | {len(s['frames'])} images | "
              f"click uncertainty {s['bracket_us']/1000:.1f} ms | "
              f"median / largest image gap {gaps} | {', '.join(s['warnings']) or 'isolated'}")
    template = (ROOT / "playtest/review.html").read_text(encoding="utf-8")
    # The template receives numbers and fixed field names only.
    output = folder / "review.html"
    with output.open("x", encoding="utf-8") as dest:
        dest.write(template.replace("__ENCOUNTER__", json.dumps(encounter)))
    print("Local comparison saved in", output)


def run(game):
    if not CAPTURE.is_file():
        raise ValueError("Build the playtest executable first. See docs/PHASE0.md.")
    state = inventory(game)
    if state["shipping_sha256"] != SHIPPING or state["steam_build"] != BUILD:
        raise ValueError("Game build changed. Recheck the baseline before testing.")
    folder = ROOT / "build/playtests" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S_%fZ")
    folder.parent.mkdir(parents=True, exist_ok=True)
    print("Realblivion | Phase 0 | Sword encounter v2\n"
          "F8 starts private game-window capture. Only short windows around left clicks are saved.\n"
          "No audio, control of the game or uploads. Close this window to quit.", flush=True)
    exe = game / "OblivionRemastered/Binaries/Win64" / EXE
    try:
        status = subprocess.run([CAPTURE, "--capture", exe.resolve(), folder], check=False,
                                stderr=subprocess.PIPE, text=True, errors="replace")
        if status.returncode:
            raise ValueError(status.stderr.strip() or f"Recorder exited with code {status.returncode}.")
        with (folder / "build.json").open("x", encoding="utf-8") as dest:
            json.dump(dict(state, recorder_version=2), dest, indent=2)
        report(folder)
    except (OSError, ValueError, csv.Error) as error:
        with folder.with_suffix(".log").open("x", encoding="utf-8") as log:
            print(type(error).__name__, str(error), file=log)
        raise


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
