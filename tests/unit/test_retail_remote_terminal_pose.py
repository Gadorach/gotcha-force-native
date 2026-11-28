"""Pin the distinction between retained local poses and moving receivers."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_terminal_pose as terminal


class RemoteTerminalPoseTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((terminal.s.MAPS / "gg4e08-remote-terminal-pose.json").read_bytes())

    def test_local_pose_retains_while_its_root_moves(self):
        poses = {(p["visit_from_x"], p["seat"]): p for p in self.receipt["poses"]}
        self.assertEqual(len(poses), 12)
        for seat, active_visit in ((0, 8), (1, 2), (2, 3)):
            last_active = poses[active_visit, seat]
            self.assertTrue(last_active["idle_lanes_live"])
            for visit in terminal.VISITS:
                if visit <= active_visit:
                    continue
                p = poses[visit, seat]
                self.assertFalse(p["idle_lanes_live"])
                self.assertEqual(p["ground_mode"], 3)
                self.assertEqual(p["prior_hit_token"], 3)
                self.assertEqual(p["local_pose_sha256"], last_active["local_pose_sha256"])
                self.assertNotEqual(p["raw_pose_cursor_1cdc_bits"], last_active["raw_pose_cursor_1cdc_bits"])
            self.assertGreater(float(poses[19, seat]["displacement_from_open_units"]), 300)
        for p in poses.values():
            self.assertLess(float(p["installed_local_quaternion_max_error"]), .000001)
            self.assertGreater(float(p["previous_sample_quaternion_max_error"]), .0001)
        self.assertGreater(float(poses[2, 1]["receiver_max_error"][2]), 3)
        self.assertGreater(float(poses[3, 2]["installed_local_translation_max_error"]), 7)
        self.assertEqual(poses[3, 2]["installed_local_translation_error_axis"], [1, 1])

    def test_special_root_and_projection_cannot_stand_in_for_hit_admission(self):
        scopes = self.receipt["tau_root_controls"]
        self.assertEqual([s["visit_from_x"] for s in scopes], list(terminal.VISITS))
        for s in scopes:
            self.assertTrue(s["ordinary_centre_unchanged"])
            old, new = map(terminal.values, (s["actual_centre_bits"], s["offset_plus_16_centre_bits"]))
            self.assertEqual((old[0], old[2]), (new[0], new[2]))
            self.assertAlmostEqual(new[1]-old[1], 16, places=4)
        masks = self.receipt["projected_narrow_masks"]
        for visit, actual, wrong, row in zip(terminal.VISITS, ("01000", "41800", "E0842", "00000"),
                                             ("01000", "4D800", "FFE42", "FFEFB"), masks, strict=True):
            self.assertEqual((row["visit_from_x"], row["masks"]), (visit, [actual]*4+[wrong]))

    def test_locked_priors_and_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], terminal.PRIOR)
        for name, digest in terminal.PRIOR.items():
            self.assertEqual(sha256((terminal.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                terminal.export(None, None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
