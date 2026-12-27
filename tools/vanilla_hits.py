"""Count potential hit observations in stock TES4 scripts. Never export script text."""
import argparse
from collections import Counter
from pathlib import Path
import re
import struct
import sys

from phase0 import ORDER, find_game

HEADER = struct.Struct("<4sI4sII")
FIELD = struct.Struct("<4sH")
HIT = re.compile(rb"^[ \t]*begin[ \t]+onhit\b", re.M)
WEAPON = re.compile(rb"^[ \t]*begin[ \t]+onhitwith\b", re.M)
PLAYER = re.compile(rb"^[ \t]*begin[ \t]+onhit[ \t]+player[ \t]*$", re.M)
BOUNDARY = re.compile(rb"^[ \t]*(begin|end)\b", re.M)
HEALTH = re.compile(rb"\bget(?:av|actorvalue)[ \t]+health\b")


def classify(source):
    # Lexical leads only. A matching line cannot prove execution order or runtime behavior.
    code = re.sub(rb'"[^"\r\n]*"|;[^\r\n]*', b" ", source.lower()).replace(b"\r", b"\n")
    events = set()
    if HIT.search(code):
        events.add("onhit")
    if WEAPON.search(code):
        events.add("onhitwith")
    for start in PLAYER.finditer(code):
        events.add("onhit_player")
        end = BOUNDARY.search(code, start.end())
        if not end or end[1] != b"end":
            continue
        block = code[start.end():end.start()]
        if any(not block[:m.start()].rstrip().endswith(b".") for m in HEALTH.finditer(block)):
            events.add("unqualified_health_in_player_hit")
    return events


def scripts(group):
    while group:
        if len(group) < HEADER.size:
            raise ValueError("Truncated script header.")
        tag, size, flags, _, _ = HEADER.unpack_from(group)
        if tag != b"SCPT" or flags != bytes(4) or size > len(group) - HEADER.size:
            raise ValueError("Unsupported or incomplete script record.")
        record = group[HEADER.size:HEADER.size + size]
        group = group[HEADER.size + size:]
        fields = {}
        while record:
            if len(record) < FIELD.size:
                raise ValueError("Truncated field header.")
            key, length = FIELD.unpack_from(record)
            if key == b"XXXX" or length > len(record) - FIELD.size:
                raise ValueError("Unsupported or incomplete script field.")
            if key in (b"SCHR", b"SCDA", b"SCTX"):
                if key in fields:
                    raise ValueError("Duplicate script field.")
                fields[key] = record[FIELD.size:FIELD.size + length]
            record = record[FIELD.size + length:]
        meta = fields.get(b"SCHR", b"")
        compiled = fields.get(b"SCDA", b"")
        if (len(meta) != 20 or not compiled or not fields.get(b"SCTX") or
                int.from_bytes(meta[8:12], "little") != len(compiled)):
            raise ValueError("Missing script data or inconsistent compiled size.")
        yield classify(bytes(fields[b"SCTX"]))


def scan(path):
    # Deliberately limited to the two tested game files and ordinary script groups.
    total = Counter()
    limit = path.stat().st_size
    with path.open("rb") as data:
        header = data.read(HEADER.size)
        if len(header) != HEADER.size or header[:4] != b"TES4":
            raise ValueError("Expected a TES4 header.")
        data.seek(HEADER.size + HEADER.unpack(header)[1])
        while data.tell() < limit:
            start = data.tell()
            raw = data.read(HEADER.size)
            if len(raw) != HEADER.size:
                raise ValueError("Truncated top-level group.")
            tag, size, kind, level, _ = HEADER.unpack(raw)
            if tag != b"GRUP" or level or size < HEADER.size or start + size > limit:
                raise ValueError("Invalid top-level group.")
            if kind == b"SCPT":
                if size > 16 * 1024 * 1024:
                    raise ValueError("Unexpectedly large script group.")
                payload = data.read(size - HEADER.size)
                if len(payload) != size - HEADER.size:
                    raise ValueError("Incomplete script group.")
                for events in scripts(memoryview(payload)):
                    total["records"] += 1
                    total.update(events)
            data.seek(start + size)
    if not total:
        raise ValueError("No script records found.")
    return dict(sorted(total.items()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, help="Steam game root")
    args = parser.parse_args()
    try:
        root = ((args.game or find_game()) / ORDER).parent
        for name in ("Oblivion.esm", "AltarESPMain.esp"):
            print(name, scan(root / name))
    except OSError as exc:
        sys.exit(f"Cannot read stock data ({type(exc).__name__}). Check --game.")
    except ValueError as exc:
        sys.exit(str(exc))
