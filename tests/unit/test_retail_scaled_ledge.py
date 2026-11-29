"""Pin the old refresh sample separately from target and newer applied size."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_scaled_ledge as ledge


class ScaledLedgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((ledge.s.MAPS/"gg4e08-scaled-ledge.json").read_bytes())

    def test_settled_size_reverses_the_crossing_in_both_directions(self):
        self.assertEqual((self.receipt["portable_dimension_words"], self.receipt["portable_crossings"]), (112, 8))
        for actor, unit, scaled in zip(self.receipt["cases"], (80, 140), (112, 98), strict=True):
            by_arm = {case["arm"]: case for case in actor["cases"]}
            a, b, c = [by_arm[name] for name in ("unit", "settled-size", "late-request")]
            self.assertEqual((a["consumed_step_limit"], b["consumed_step_limit"]),
                             (ledge.d.bits(unit), ledge.d.bits(scaled)))
            self.assertNotEqual(a["step_kept_upper_y"], b["step_kept_upper_y"])
            self.assertEqual(a["step_kept_upper_y"], c["step_kept_upper_y"])
            self.assertEqual(b["step_kept_upper_y"], c["target_would_keep_upper_y"])

    def test_refresh_uses_earlier_scale_even_when_it_changes_the_verdict(self):
        machine = self.receipt["cases"][1]
        arm = next(row for row in machine["cases"] if row["arm"]=="refresh-boundary")
        self.assertEqual((arm["visit"], arm["refresh_scale"], arm["applied_scale_at_walk"], arm["consumed_step_limit"]),
                         (13, "3F3FFFFF", "3F333333", "42D1FFFF"))
        self.assertFalse(arm["step_kept_upper_y"])
        self.assertTrue(arm["newer_applied_scale_would_keep_upper_y"])
        self.assertEqual((arm["next_world"]["step_limit"], arm["next_world"]["selector"]), ("42C40000", 3))

    def test_pinned_inputs_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], ledge.PRIOR)
        for name, digest in ledge.PRIOR.items():
            ledge.s.read_metadata(ledge.s.MAPS/name, digest)
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                ledge.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
