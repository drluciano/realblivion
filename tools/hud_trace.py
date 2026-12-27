"""Build a private timeline from an existing R10-layout v2 trial. No live capture."""
import argparse
import csv
import json
from pathlib import Path
from statistics import median
import subprocess
import sys

from playtest import BUILD, ROOT, SHIPPING, read_encounter, rows

SCANNER = ROOT / "build/phase0/RealblivionHud.exe"
GAP_US = 75000


def scan(folder, count):
    result = subprocess.run([SCANNER, folder.resolve(), str(count)], capture_output=True,
                            text=True, errors="replace")
    if result.returncode:
        raise ValueError(result.stderr.strip() or "HUD scanner failed.")
    samples = []
    for row in csv.reader(result.stdout.splitlines()):
        index, marker, fill = map(int, row)
        if index != len(samples) or marker not in (0, 1, 2) or not -1 <= fill <= 150:
            raise ValueError("Unexpected HUD measurement.")
        samples.append((marker, None if fill == -1 else fill))
    if len(samples) != count:
        raise ValueError("Incomplete HUD measurements.")
    return samples


def flashes(frames):
    """Group consecutive detections once per timeline. Never pair them to clicks."""
    events = []
    for i, (time, color, _) in enumerate(frames):
        if not color or i + 1 == len(frames):
            continue
        if i and frames[i-1][1] == color and time - frames[i-1][0] <= GAP_US:
            continue
        if frames[i+1][1] != color or frames[i+1][0] - time > GAP_US:
            continue
        # A disappearing panel, a gap or a second flash invalidates the comparison.
        event = dict(frame=i, after=None, before_px=None, after_px=None)
        events.append(event)
        if i < 2 or frames[i-1][1] or frames[i-2][1]:
            continue
        j = i
        while j < len(frames) and frames[j][0] < time + 500000:
            j += 1
        if j == len(frames):
            continue
        if any(frames[k][2] is None or (k > i-2 and frames[k][0] - frames[k-1][0] > GAP_US)
               for k in range(i-2, j+1)):
            continue
        k = i
        while k <= j and frames[k][1] == color:
            k += 1
        if k > j or any(frames[n][1] for n in range(k, j+1)):
            continue
        event.update(after=j, before_px=median(f[2] for f in frames[i-2:i+1]),
                     after_px=median(f[2] for f in frames[j-2:j+1]))
    return events


def timeline(folder):
    state = json.loads((folder / "build.json").read_text(encoding="utf-8"))
    if (not isinstance(state, dict) or state.get("recorder_version") != 2 or
            state.get("steam_build") != BUILD or state.get("shipping_sha256") != SHIPPING):
        raise ValueError("Expected a recorder v2 trial on the R01 build.")
    presses = [s["down_us"] for s in read_encounter(folder)]
    times = [t for _, t in rows(folder, "frames.csv", ["frame", "us"], 2100)]
    pixels = scan(folder, len(times))
    frames = [[t, color, fill] for t, (color, fill) in zip(times, pixels, strict=True)]
    data = dict(presses=presses, frames=frames, events=flashes(frames), gap=GAP_US)
    template = (ROOT / "playtest/timeline.html").read_text(encoding="utf-8")
    with (folder / "timeline.html").open("x", encoding="utf-8") as dest:
        dest.write(template.replace("__TRACE__", json.dumps(data)))
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, help="Private v2 trial directory")
    try:
        trace = timeline(parser.parse_args().folder)
        print(len(trace["presses"]), "presses,", len(trace["frames"]), "images,",
              len(trace["events"]), "candidate flashes. Open timeline.html in the trial directory.")
        for event in trace["events"]:
            print(event)
    except (ValueError, OSError, csv.Error) as error:
        sys.exit(str(error))
