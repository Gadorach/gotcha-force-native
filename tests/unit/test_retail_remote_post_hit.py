"""Pin distinct accepted-hit, pose-retention, flight and return boundaries."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_post_hit as post


class RemotePostHitTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((post.s.MAPS / "gg4e08-remote-post-hit.json").read_bytes())

    def test_airborne_step_and_body_yaw_are_independent(self):
        self.assertEqual(self.receipt["returning_visits"], 100)
        self.assertEqual((self.receipt["shared_lower_state"], self.receipt["shared_launch_subtype"]), (62, 5))
        self.assertEqual(self.receipt["source_travel_rate"], 1)
        cases = self.receipt["cases"]
        self.assertEqual([(a["hit_visit"], a["seat"], a["hp_after"]) for a in cases], [(2, 1, 216), (3, 2, 56), (8, 0, 163)])
        self.assertEqual([a["exact_airborne_updates"] for a in cases], [46, 47, 48])
        for a in cases:
            self.assertNotEqual(a["reaction_yaw_bits"], a["body_yaw_at_seed_bits"])
            self.assertEqual(a["first_air_root_bits"], a["body_yaw_only_control_root_bits"])
            self.assertNotEqual(a["first_air_root_bits"], a["motion_yaw_control_root_bits"])
            self.assertEqual(a["first_air_root_bits"][1], a["motion_yaw_control_root_bits"][1])

    def test_retention_and_return_have_separate_clocks(self):
        cases = self.receipt["cases"]
        self.assertEqual([a["held_following_visits"] for a in cases], [27, 33, 31])
        self.assertEqual([a["launch_to_landing_handoff_visit"] for a in cases], [49, 52, 57])
        self.assertEqual([a["first_nonpositive_ballistic_y_visit"] for a in cases], [49, 51, 57])
        for a in cases:
            landing = a["launch_to_landing_handoff_visit"]
            self.assertGreater(a["mode3_damped_pose_updates"], a["held_following_visits"])
            self.assertEqual((a["first_planar_stop_visit"], a["recovery_subtype_visit"],
                              a["two_foot_mode_returns_visit"], a["idle_lower_returns_visit"]),
                             (landing+3, landing+8, landing+10, landing+15))

    def test_locked_priors_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], post.PRIOR)
        for name, digest in post.PRIOR.items():
            self.assertEqual(sha256((post.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                post.export(None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
