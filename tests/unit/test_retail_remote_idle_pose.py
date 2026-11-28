"""Pin source-neutral playback and the distinct grounded-y write."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_idle_pose as idle


class RemoteIdlePoseTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((idle.s.MAPS / "gg4e08-remote-idle-pose.json").read_bytes())

    def test_neutral_unit_rate_wrap_uses_separate_raw_cursor(self):
        loop = self.receipt["neutral_repeat"]
        self.assertEqual((loop["first_cursor"], loop["last_cursor"], loop["returning_neutral_visits"]), (126, 249, 123))
        self.assertEqual(loop["period_at_unit_rate"], 116)
        self.assertEqual((loop["matching_observations_at_plus_116"], loop["matching_observations_at_plus_117"]), (8, 0))
        self.assertEqual([(r["cursor"], r["installed_corresponding_frame"]) for r in loop["wrap_samples"]],
                         [(230, 114), (231, 115), (232, 0), (233, 1), (234, 2)])
        self.assertEqual(sum(loop["installed_bone_one_local_y_ulp_counts"].values()), 124)
        self.assertEqual(max(map(int, loop["installed_bone_one_local_y_ulp_counts"])), 2)
        self.assertEqual(loop["end_inclusive_exact_bone_one_local_y_count"], 0)

    def test_only_grounded_y_propagates_to_the_two_paid_launches(self):
        for case, frame in zip(self.receipt["paid_grounded_translation"], (11, 16), strict=True):
            self.assertEqual((case["grounded_table_slot"], case["grounded_handler"]), (0, "80046F08"))
            self.assertEqual(case["source_cursor"] % 116, frame)
            self.assertEqual(case["installed_corresponding_frame"], frame)
            first, ground, control = (case[k] for k in ("first_world", "grounded_world", "prior_y_control"))
            self.assertEqual(first["local_y_bits"], ground["local_y_bits"])
            self.assertEqual(idle.bits(idle.f32(first["adjust_y_bits"])+idle.f32(ground["ground_velocity_y_bits"])),
                             ground["adjust_y_bits"])
            self.assertEqual(control["adjust_y_bits"], first["adjust_y_bits"])
            self.assertEqual(control["point_bone_world_y_bits"], first["point_bone_world_y_bits"])
            self.assertEqual(control["ground_velocity_y_bits"], ground["ground_velocity_y_bits"])
            self.assertTrue(case["look_tail_preserves_selected_matrix"])
            live, restored = (idle.values(case[k]) for k in ("live_source_point_bits", "prior_y_source_point_bits"))
            self.assertEqual((live[0], live[2]), (restored[0], restored[2]))
            self.assertLess(live[1], restored[1])
            self.assertLess(float(case["remaining_point_distance_after_control"]), .0001)

    def test_prior_inputs_physical_bounds_and_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], idle.PRIOR)
        for name, digest in self.receipt["prior_receipts"].items():
            self.assertEqual(sha256((idle.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            idle.split("x"*80_001, "source-idle-", 80_000)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                idle.export(None, None, None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
