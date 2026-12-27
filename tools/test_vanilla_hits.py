"""Small, invented records only. No Bethesda data needed for tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from vanilla_hits import classify, scan, scripts, FIELD, HEADER


def field(name, value):
    return FIELD.pack(name, len(value)) + value


def record(source, code_size=2, extra=b""):
    metadata = bytes(8) + code_size.to_bytes(4, "little") + bytes(8)
    body = field(b"SCHR", metadata) + field(b"SCDA", b"AA") + field(b"SCTX", source) + extra
    return HEADER.pack(b"SCPT", len(body), bytes(4), 1, 0) + body


class HitsTest(unittest.TestCase):
    def test_qualifiers_comments_strings_and_scope(self):
        source = b'; begin OnHitWith\nbegin OnHit Player ;test\r\n'
        for expr in (b'; GetAV Health', b'Target.GetActorValue Health',
                     b'player .  getav health', b'message "getav health; getav health"',
                     b'end\nbegin GameMode\ngetav health', b'getav healthBoost'):
            with self.subTest(expr=expr):
                self.assertEqual(classify(source + expr + b'\nend'), {"onhit", "onhit_player"})
        self.assertIn("unqualified_health_in_player_hit",
                      classify(source + b'if getactorvalue health < 1\rendif\rend'))
        self.assertEqual(classify(b"begin OnHitWith sword\nend"), {"onhitwith"})
        self.assertEqual(classify(b"begin OnHit player2\nend"), {"onhit"})

    def test_record_count_not_line_count(self):
        with TemporaryDirectory() as folder:
            p = Path(folder) / "test.esm"
            payload = record(b"begin onhit\nend\n" * 3) + record(b"begin OnHitWith mace\nend")
            body = (HEADER.pack(b"TES4", 0, bytes(4), 0, 0) +
                    HEADER.pack(b"GRUP", HEADER.size + len(payload), b"SCPT", 0, 0) + payload)
            p.write_bytes(body)
            self.assertEqual(scan(p), {"records": 2, "onhit": 1, "onhitwith": 1})
            self.assertEqual(p.read_bytes(), body)
            for size in (1, HEADER.size, len(body)-1):
                p.write_bytes(body[:size])
                with self.assertRaises(ValueError):
                    scan(p)

    def test_reject_bad_fields(self):
        for payload in (b"x", record(b"x", 3), record(b""), record(b"x")[:-1],
                        record(b"x", extra=field(b"XXXX", b"x")),
                        record(b"x", extra=field(b"SCDA", b"x"))):
            with self.assertRaises(ValueError):
                list(scripts(memoryview(payload)))
