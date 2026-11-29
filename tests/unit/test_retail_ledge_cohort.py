"""Keep unscaled walk, next-world correction, and native scope separate."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_ledge_cohort as cohort


class LedgeCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((cohort.s.MAPS/"gg4e08-ledge-cohort.json").read_bytes())

    def test_each_normal_actor_keeps_its_own_limit_and_visit_bound(self):
        self.assertEqual((self.receipt["source_stage_member"], self.receipt["unit_applied_scale"],
                          self.receipt["native_matched_endpoints"]), (473, 1, 8))
        self.assertEqual(self.receipt["prior_receipts"], cohort.PRIOR)
        cases = self.receipt["cases"]
        self.assertEqual(sum(c["returning_world_visits"] for c in cases), 920)
        timings = ((15, 31, 53), (15, 30, 58), (139, 174, 195), (79, 108, 129),
                   (23, 45, 72), (16, 31, 53), (9, None, 22), (11, None, 24))
        for i, (result, actor, timing) in enumerate(zip(cases, cohort.CASES, timings, strict=True)):
            model, member, hp, limit, config, _, digest = actor
            self.assertEqual((result["borg"], result["normal_spec_record"], result["member"],
                              result["member_sha256"], result["level_one_hp"], result["observed_unscaled_limit"],
                              result["live_class_config"]), (f"gg4e08:{model:04x}", 0, member, digest, hp, limit, config))
            self.assertEqual((result["seat"], result["returning_world_visits"], result["neutral_control_visits"],
                              result["analog_only_control_visits"]), (i % 2, cohort.VISITS[i//2], 4, 4))
            self.assertEqual((result["crossing"]["visit"], result["first_static_landing"], result["returned_idle"]), timing)

    def test_actor_pass_verdict_is_not_the_next_world_root(self):
        for c in self.receipt["cases"]:
            edge = c["crossing"]
            falls = c["observed_unscaled_limit"] < 100
            self.assertEqual(edge["kept_upper_y"], falls)
            self.assertEqual(edge["actor_root"][1], cohort.ledge.UP if falls else cohort.ledge.DOWN)
            self.assertEqual(edge["next_actor_pass"]["selector"], 6 if falls else 3)
            self.assertEqual(edge["next_actor_pass"]["root"][1], edge["actor_root"][1])
            if not falls:
                self.assertGreater(cohort.d.scalar(edge["next_world_root"][1]), 109)
        raised = self.receipt["cases"][3]["upper_approach_root_y_samples"]
        self.assertEqual([n for n, _ in raised], list(range(31, 39)))
        self.assertGreater(max(cohort.d.scalar(y) for _, y in raised), 113)

    def test_no_overwrite_and_output_extent(self):
        with TemporaryDirectory() as tmp:
            out = Path(tmp)/"existing"
            out.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cohort.export(None, None, None, None, None, out)
            self.assertEqual(out.read_bytes(), b"keep")
        with self.assertRaises(ValueError):
            cohort.decode("cohort-open: 000A", 0)
