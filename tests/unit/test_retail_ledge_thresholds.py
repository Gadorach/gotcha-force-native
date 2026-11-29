"""Protect the strict short-ledge decisions and the native default comparison."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_ledge_thresholds as thresholds


class LedgeThresholdTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((thresholds.s.MAPS/"gg4e08-ledge-thresholds.json").read_bytes())

    def test_three_routes_distinguish_default_without_inference(self):
        self.assertEqual(self.receipt["native_default_limit"], 45)
        self.assertEqual(self.receipt["prior_receipts"], thresholds.PRIOR)
        cases = self.receipt["routes"]
        shape = [(r["stage_member"], r["drop_height"], r["primary_geometric_triangles"],
                  r["native_changes_from_default"]) for r in cases]
        self.assertEqual(shape, [(446, 45, [963, 511], 1), (446, 50, [745, 903], 1), (444, 70, [38, 217], 1)])
        expected = ((("000a", 40, 20, True, False), ("0004", 50, 20, False, False)),
                    (("000a", 40, 13, True, True), ("0004", 50, 13, False, True)),
                    (("0501", 70, 71, False, True), ("0629", 60, 14, True, True)))
        for row, want in zip(cases, expected, strict=True):
            have = tuple((a["borg"].removeprefix("gg4e08:"), a["observed_unscaled_limit"], a["crossing"]["visit"],
                          a["source_keeps_upper_y"], a["native_default_keeps_upper_y"]) for a in row["actors"])
            self.assertEqual(have, want)

    def test_world_tail_does_not_relabel_equality(self):
        for route in self.receipt["routes"]:
            for actor in route["actors"]:
                crossing = actor["crossing"]
                later = actor["world_samples"][-1]
                self.assertEqual(later["visit"], crossing["visit"]+1)
                if not actor["source_keeps_upper_y"]:
                    self.assertEqual(crossing["actor_root"][1], crossing["to_floor"])
                    self.assertEqual(crossing["next_actor_pass"]["root"][1], crossing["to_floor"])
                    self.assertGreater(thresholds.d.scalar(later["root"][1]), route["lower_y"])
                else:
                    self.assertEqual(crossing["actor_root"][1], crossing["from_floor"])
                    self.assertEqual(crossing["next_actor_pass"]["selector"], 6)

    def test_no_overwrite_and_report_bound(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                thresholds.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
        with self.assertRaises(ValueError):
            thresholds.decode("cohort-open: 000A\n", 0)
