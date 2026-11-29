"""Pin static contact, ordinary landing and alternate return independently."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_support_departure as d


class SupportDepartureTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((d.s.MAPS/"gg4e08-static-support-departure.json").read_bytes())

    def test_ordinary_threshold_and_pose_contact(self):
        self.assertEqual(self.receipt["portable_verdict_matches"], 8)
        self.assertEqual(sum(c["pre_contact_fall_updates"] for c in self.receipt["normal"]), 26)
        for case, limit, touch, neutral in zip(self.receipt["normal"], (40, 140), (13, 15), (39, 41), strict=True):
            self.assertEqual([r["drop"] for r in case["drop_cases"]], [limit-1, limit, limit+1])
            self.assertEqual([r["falling"] for r in case["drop_cases"]], [False, False, True])
            self.assertTrue(case["previous_y_equality_control"])
            edges = {e["visit"]: e for e in case["edges"]}
            snap = edges[touch]
            self.assertEqual((snap["selector"], snap["airborne_cache"]), (7, 1))
            self.assertEqual(d.bits(d.scalar(snap["root_y"])+d.scalar(snap["contact_offset"])), d.FLOOR)
            self.assertEqual((edges[touch+1]["airborne_cache"], edges[neutral]["selector"],
                              edges[neutral+1]["selector"]), (0, 0, 13))

    def test_alternate_touchdown_is_not_grounded_landing(self):
        for case, touch in zip(self.receipt["alternate_type_6"], (83, 70), strict=True):
            self.assertEqual(case["first_correction_inlet_flags"], "00000040")
            edges = {r["visit"]: r for r in case["edges"]}
            self.assertEqual(edges[20]["lower"], 39)
            self.assertEqual((edges[touch]["selector"], edges[touch]["airborne_cache"], edges[touch]["root"][1]),
                             (0, 1, d.FLOOR))
            self.assertEqual((edges[touch+1]["selector"], edges[touch+1]["lower"]), (38, 50))
            self.assertNotIn(7, {row["selector"] for row in case["edges"]})

    def test_pinned_inputs_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], d.PRIOR)
        for name, digest in d.PRIOR.items():
            d.s.read_metadata(d.s.MAPS/name, digest)
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                d.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
