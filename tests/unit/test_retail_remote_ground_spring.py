"""Pin the matched scalar update without claiming a receiver or runtime match."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_ground_spring as spring


class RemoteGroundSpringTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((spring.s.MAPS / "gg4e08-remote-ground-spring.json").read_bytes())

    def test_minimum_lift_and_prior_velocity_are_independent(self):
        self.assertEqual([p["press_visit"] for p in self.receipt["source_cases"]], [1, 6])
        for p in self.receipt["source_cases"]:
            both, second, first, none, cold = p["controls"]
            self.assertEqual([tuple(r["included_bones"]) for r in p["controls"]], list(spring.ARMS))
            self.assertEqual(both["velocity_bits"], first["velocity_bits"])
            self.assertNotEqual(both["velocity_bits"], second["velocity_bits"])
            self.assertEqual(none["velocity_bits"], spring.bits(.75*spring.f32(p["prior_velocity_bits"])))
            self.assertEqual(cold["chosen_lift_bits"], both["chosen_lift_bits"])
            self.assertTrue(cold["prior_velocity_cleared"])
            self.assertNotEqual(cold["velocity_bits"], both["velocity_bits"])

    def test_warmed_y_matches_but_leg_capsules_are_not_translation_only(self):
        native = self.receipt["installed_projection"]
        self.assertEqual((native["warmed_pose_samples"], native["warmed_exact_bone_one_heights"]), (124, 78))
        self.assertLess(float(native["max_warmed_bone_one_y_error"]), .000025)
        cold, warm = ([p for p in native["split_pose_projections"] if p["warmup_periods"] == period]
                      for period in range(2))
        for a, b in zip(cold, warm, strict=True):
            self.assertEqual(a["native_marker_aligned_visit"], b["native_marker_aligned_visit"])
            self.assertGreater(float(a["error_from_live_source_point"]), .001)
            self.assertLess(float(b["error_from_live_source_point"]), .0001)
        for p in self.receipt["source_cases"]:
            self.assertEqual(p["spring_only_matches_final_bones"], list(range(14)))
            self.assertEqual(p["basis_changed_bones"], list(range(14, 20)))
            self.assertEqual([(r["descriptor"], r["logical_bone"]) for r in p["capsule_projections"]], [(4, 15), (5, 18)])
            for r in p["capsule_projections"]:
                self.assertGreater(min(map(float, r["spring_only_endpoint_errors"])), .001)

    def test_checks_priors_and_refuses_an_existing_output(self):
        self.assertEqual(self.receipt["prior_receipts"], spring.PRIOR)
        for name, digest in spring.PRIOR.items():
            self.assertEqual(sha256((spring.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                spring.export(None, None, None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
