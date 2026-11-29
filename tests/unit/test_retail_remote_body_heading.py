"""Keep the source turn and motion yaws distinct through recovery."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_body_heading as heading


class RemoteBodyHeadingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((heading.s.MAPS / "gg4e08-remote-body-heading.json").read_bytes())

    def test_turn_inlet_and_recovery_copy(self):
        cases = self.receipt["cases"]
        self.assertEqual(sum(c["turn_visits"] for c in cases), self.receipt["retained_turn_steps"])
        self.assertEqual([c["program_observations"] for c in cases], [49, 47, 49])
        for c, sector, hit_yaw, land_yaw, bearing, recovery_visit in zip(
                cases, (1, 3, 0), ("FF9E", "0001", "0998"), ("D6FA", "275C", "0998"),
                ("C026", "3F74", "8998"), (66, 58, 61), strict=True):
            self.assertEqual(c["seed"]["sector"], sector)
            self.assertEqual(c["named_cuts"][0]["body_yaw"], hit_yaw)
            self.assertEqual(c["named_cuts"][-1]["body_yaw"], land_yaw)
            self.assertTrue(all(cut["motion_yaw"] == bearing for cut in c["named_cuts"]))
            self.assertEqual(c["recovery_copy"], {"visit": recovery_visit, "body_yaw": land_yaw,
                                                  "motion_yaw_before": bearing, "motion_yaw_after": land_yaw})
            self.assertEqual(set(c["pose_rate_counts"]), set(heading.RATES))
            self.assertEqual(sum(c["pose_rate_counts"].values()), c["turn_visits"])

    def test_zero_rate_control_is_signed(self):
        sasuke, remote, tau = [c["single_rate_controls"][0] for c in self.receipt["cases"]]
        self.assertEqual(sasuke, {"pose_rate": 0, "body_yaw": "FF9E", "complete": False})
        self.assertEqual(remote, {"pose_rate": 0, "body_yaw": "3F74", "complete": True})
        self.assertEqual(tau, {"pose_rate": 0, "body_yaw": "0998", "complete": True})

    def test_pinned_inputs_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], heading.PRIOR)
        for name, digest in heading.PRIOR.items():
            heading.s.read_metadata(heading.s.MAPS / name, digest)
        with TemporaryDirectory() as tmp:
            dest = Path(tmp) / "existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                heading.export(None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
