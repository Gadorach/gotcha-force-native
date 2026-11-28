"""Keep the direct and installed leg matches distinct from receiver publication."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_leg_pose as leg


class RemoteLegPoseTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((leg.s.MAPS / "gg4e08-remote-leg-pose.json").read_bytes())

    def test_paid_legs_and_knee_capsules_match_in_both_probes(self):
        cases = self.receipt["compared_legs"]
        self.assertEqual([(p["press_visit"], p["hip"]) for p in cases], [(1, 14), (1, 17), (6, 14), (6, 17)])
        for case in cases:
            self.assertEqual(case["axes"], [-2, 3, 1, 2, 3])
            self.assertGreater(float(case["foot_constraint_matrix_delta"]), .0001)
            self.assertEqual([r["bone"] for r in case["matrices"]], list(range(case["hip"], case["foot"]+1)))
            for row in case["matrices"]:
                for mode in ("supplied_source", "installed_warm"):
                    match = row[mode]
                    self.assertLess(float(match["basis_max_error"]), .000001)
                    self.assertLess(float(match["translation_error"]), .00005)
                    if row["bone"] in (15, 18):
                        capsule = match["capsule_projection"]
                        self.assertEqual(capsule["descriptor"], 4 if row["bone"] == 15 else 5)
                        self.assertLess(max(map(float, capsule["endpoint_errors"])), .00005)
                    else:
                        self.assertNotIn("capsule_projection", match)

    def test_priors_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], leg.PRIOR)
        for name, digest in leg.PRIOR.items():
            self.assertEqual(sha256((leg.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                leg.export(None, None, None, None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
