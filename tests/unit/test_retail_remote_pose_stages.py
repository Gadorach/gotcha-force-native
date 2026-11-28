"""Pin the source stage changes separately from portable pose projection."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_pose_stages as poses


class RemotePoseStagesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((poses.s.MAPS / "gg4e08-remote-pose-stages.json").read_bytes())
        cls.rows = cls.receipt["poses"]

    def test_ground_and_angle_controls_are_independent(self):
        self.assertEqual(len(self.rows), 12)
        self.assertEqual(sum(row["foot_records"] for row in self.rows), 12)
        for row in self.rows:
            self.assertEqual(row["chain_bones"], list(range(14, 20)) if row["mode"] == 0 else [])
            self.assertFalse(row["look_matrix_changed"])
        remote = next(row for row in self.rows if (row["visit_from_x"], row["seat"]) == (2, 1))
        self.assertEqual(remote["joint12_at_inlet"], ["081A", "EA05", "0000"])
        self.assertNotEqual(remote["joint12_after_look"], remote["joint12_at_inlet"])
        self.assertEqual(remote["bone12_clear_changed_bones"], [12])
        self.assertAlmostEqual(float(remote["clear_joint12_receiver_delta"]), 3.43824, places=5)

    def test_reconstruction_matches_receivers_and_masks(self):
        self.assertLess(max(float(row["native_receiver_error"]) for row in self.rows), 0.0001)
        self.assertEqual([(row["visit_from_x"], row["masks"]) for row in self.receipt["projected_masks"]],
                         [(2, ["01000"]*4), (3, ["41800"]*4), (8, ["E0842"]*4), (19, ["00000"]*4)])

    def test_prior_pins_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], poses.PRIOR)
        for name, digest in poses.PRIOR.items():
            self.assertEqual(sha256((poses.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                poses.export(None, None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
