"""Separate the natural walk decision from the returning world projection."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_natural_ledge as ledge


class NaturalLedgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads((ledge.s.MAPS/"gg4e08-natural-ledge.json").read_bytes())

    def test_different_limits_on_the_same_original_step(self):
        self.assertEqual((self.data["upper_y"], self.data["lower_y"]), (110, 10))
        gunner, machine = self.data["cases"]
        for row, limit, visit, y in ((gunner, 40, 21, ledge.UP), (machine, 140, 11, ledge.DOWN)):
            self.assertEqual((row["step_limit"], row["crossing"]), (limit, visit))
            edge = next(e for e in row["edges"] if e["visit"]==visit)
            self.assertEqual(edge["root"], [ledge.departure.bits(3800), y, ledge.START[2]])
            self.assertEqual((edge["actor_pass"]["from_floor"], edge["actor_pass"]["to_floor"], edge["cache"]),
                             (ledge.UP, ledge.DOWN, 0))
        gunner_next = next(e for e in gunner["edges"] if e["visit"]==22)
        self.assertEqual((gunner_next["selector"], gunner_next["cache"]), (6, 1))
        self.assertEqual(gunner["static_contact"]["visit"], 40)
        self.assertIsNone(machine["static_contact"])

    def test_later_machine_red_correction_is_not_the_actor_walk(self):
        machine = self.data["cases"][1]
        after = next(e for e in machine["edges"] if e["visit"]==12)
        self.assertEqual(after["actor_pass"]["root"][1], ledge.DOWN)
        self.assertEqual(after["root"][1], "42DBC398")
        self.assertEqual(machine["renewed_direction"], 23)
        self.assertEqual(self.data["native_authored_crossing_visit"], 17)

    def test_output_refuses_overwrite_and_predecessors_are_pinned(self):
        for name, digest in self.data["prior_receipts"].items():
            ledge.s.read_metadata(ledge.s.MAPS/name, digest)
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                ledge.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
