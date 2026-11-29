"""Pin Tau's source-selected scale independently from native playback."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_tau_idle_pose as tau


class TauIdlePoseTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((tau.s.MAPS / "gg4e08-tau-idle-pose.json").read_bytes())

    def test_selected_ratio_and_xyz_control(self):
        r = self.receipt
        self.assertEqual((r["idle_slot"], r["idle_scale_bits"]), (1, "3F6C4A56"))
        self.assertEqual([tau.bits(tau.f32(r["numerator_bits"])/tau.f32(d)) for d in r["denominator_bits"]],
                         r["initializer_scale_bits"])
        self.assertEqual([(row["visit_from_x"], row["idle_frame"]) for row in r["unity_controls"]], [(2, 25), (3, 26)])
        for row in r["unity_controls"]:
            self.assertEqual(tau.scaled(row["unity_local_bits"], tau.f32(r["idle_scale_bits"])), row["retained_local_bits"])
            self.assertTrue(all(x != y for x, y in zip(row["unity_local_bits"], row["retained_local_bits"], strict=True)))
            self.assertLess(float(row["installed_unity_error"]), .000001)

    def test_exact_scale_not_rounded_percent_or_y_only(self):
        r = self.receipt
        self.assertEqual((r["idle_period"], r["neutral_visits_including_inlet"]), (120, 125))
        self.assertEqual(r["exact_scaled_axis_sample_counts"], [125, 84, 56])
        errors = {name: float(value) for name, value in r["local_xyz_max_errors"].items()}
        self.assertLess(errors["exact_scale"], .000008)
        self.assertGreater(errors["unscaled"], 7)
        self.assertGreater(errors["rounded_percent_92"], .28)
        self.assertGreater(errors["scale_y_only"], .06)

    def test_prior_receipts_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], tau.PRIOR)
        for name, digest in tau.PRIOR.items():
            self.assertEqual(sha256((tau.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                tau.export(None, None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
